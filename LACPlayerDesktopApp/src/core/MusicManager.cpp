#include "../../includes/core/MusicManager.hpp"

#include <QDir>
#include <QDirIterator>
#include <QFileInfo>
#include <QSqlQuery>
#include <QSqlError>
#include <QVariant>
#include <QStringList>

#include <taglib/fileref.h>
#include <taglib/tag.h>
#include <taglib/audioproperties.h>
#include <taglib/mpegfile.h>
#include <taglib/id3v2tag.h>
#include <taglib/attachedpictureframe.h>
#include <taglib/flacfile.h>
#include <taglib/flacpicture.h>
#include <taglib/mp4file.h>
#include <taglib/mp4tag.h>
#include <taglib/mp4coverart.h>

namespace
{
AudioFormat getAudioFormat(const QString &filePath)
{
    const QString extension = QFileInfo(filePath).suffix().toLower();

    if (extension == "mp3") return AudioFormat::MP3;
    if (extension == "flac") return AudioFormat::FLAC;
    if (extension == "m4a") return AudioFormat::M4A;
    if (extension == "mp4") return AudioFormat::MP4;
    if (extension == "wav") return AudioFormat::WAV;
    if (extension == "ogg" || extension == "oga") return AudioFormat::OGG;
    if (extension == "aac") return AudioFormat::AAC;
    if (extension == "wma") return AudioFormat::WMA;
    if (extension == "opus") return AudioFormat::OPUS;
    if (extension == "aiff") return AudioFormat::AIFF;

    return AudioFormat::UNKNOWN;
}

QByteArray extractCoverImage(const QString &filePath)
{
    switch (getAudioFormat(filePath)) {
        case AudioFormat::MP3: {
            TagLib::MPEG::File file(filePath.toUtf8().constData());

            if (!file.isValid() || !file.ID3v2Tag()) {
                return {};
            }

            const auto frames = file.ID3v2Tag()->frameListMap()["APIC"];

            if (frames.isEmpty()) {
                return {};
            }

            auto *picture = dynamic_cast<TagLib::ID3v2::AttachedPictureFrame *>(frames.front());

            if (!picture) {
                return {};
            }

            const auto data = picture->picture();

            return QByteArray(data.data(), static_cast<qsizetype>(data.size()));
        }

        case AudioFormat::FLAC: {
            TagLib::FLAC::File file(filePath.toUtf8().constData());

            if (!file.isValid() || file.pictureList().isEmpty()) {
                return {};
            }

            const auto *picture = file.pictureList().front();
            const auto data = picture->data();

            return QByteArray(data.data(), static_cast<qsizetype>(data.size()));
        }

        case AudioFormat::M4A:
        case AudioFormat::MP4: {
            TagLib::MP4::File file(filePath.toUtf8().constData());

            if (!file.isValid() || !file.tag()) {
                return {};
            }

            const auto item = file.tag()->item("covr");

            if (!item.isValid()) {
                return {};
            }

            const auto covers = item.toCoverArtList();

            if (covers.isEmpty()) {
                return {};
            }

            const auto data = covers.front().data();

            return QByteArray(data.data(), static_cast<qsizetype>(data.size()));
        }

        default:
            return {};
    }
}
}

MusicManager::MusicManager(QSqlDatabase &database)
    : database_(database)
{
}

bool MusicManager::addMusicSource(
    const QString &folderPath,
    QString *errorMessage
)
{
    QFileInfo folderInfo(folderPath);

    if (!folderInfo.exists() || !folderInfo.isDir() || !folderInfo.isReadable()) {
        if (errorMessage) {
            *errorMessage = "The selected music folder is not accessible.";
        }
        return false;
    }

    QSqlQuery query(database_);

    query.prepare(R"(
        INSERT OR IGNORE INTO music_sources (folder_path)
        VALUES (:folder_path)
    )");

    query.bindValue(":folder_path", folderInfo.canonicalFilePath());

    if (!query.exec()) {
        if (errorMessage) {
            *errorMessage = query.lastError().text();
        }
        return false;
    }

    return scanSource(folderInfo.canonicalFilePath(), errorMessage);
}

bool MusicManager::scanAllSources(QString *errorMessage)
{
    QSqlQuery query(database_);

    if (!query.exec("SELECT folder_path FROM music_sources")) {
        if (errorMessage) {
            *errorMessage = query.lastError().text();
        }
        return false;
    }

    QStringList sources;

    while (query.next()) {
        sources.append(query.value(0).toString());
    }

    bool success = true;
    QStringList errors;

    for (const QString &source : sources) {
        QString scanError;

        if (!scanSource(source, &scanError)) {
            success = false;
            errors.append(source + ": " + scanError);
        }
    }

    if (!success && errorMessage) {
        *errorMessage = errors.join("\n");
    }

    return success;
}

bool MusicManager::scanSource(
    const QString &folderPath,
    QString *errorMessage
)
{
    QFileInfo folderInfo(folderPath);

    if (!folderInfo.exists() || !folderInfo.isDir() || !folderInfo.isReadable()) {
        if (errorMessage) {
            *errorMessage = "The music source is not accessible: " + folderPath;
        }
        return false;
    }

    QSqlQuery sourceQuery(database_);

    sourceQuery.prepare(R"(
        SELECT id
        FROM music_sources
        WHERE folder_path = :folder_path
    )");

    sourceQuery.bindValue(":folder_path", folderInfo.canonicalFilePath());

    if (!sourceQuery.exec() || !sourceQuery.next()) {
        if (errorMessage) {
            *errorMessage = sourceQuery.lastError().text();
        }
        return false;
    }

    const int sourceId = sourceQuery.value(0).toInt();

    QDirIterator iterator(
        folderInfo.canonicalFilePath(),
        QDir::Files | QDir::Readable,
        QDirIterator::Subdirectories
    );

    while (iterator.hasNext()) {
        const QString filePath = iterator.next();

        if (getAudioFormat(filePath) == AudioFormat::UNKNOWN) {
            continue;
        }

        QString trackError;

        if (!scanTrack(sourceId, filePath, &trackError)) {
            if (errorMessage) {
                *errorMessage = trackError;
            }
            return false;
        }
    }

    return true;
}

bool MusicManager::scanTrack(
    int sourceId,
    const QString &filePath,
    QString *errorMessage
)
{
    QFileInfo fileInfo(filePath);

    TagLib::FileRef fileRef(filePath.toUtf8().constData());

    if (fileRef.isNull() || !fileRef.tag()) {
        return true;
    }

    TagLib::Tag *tag = fileRef.tag();
    TagLib::AudioProperties *properties = fileRef.audioProperties();

    MusicTrack track;

    track.sourceId = sourceId;
    track.filePath = fileInfo.canonicalFilePath();
    track.fileName = fileInfo.fileName();
    track.fileExtension = fileInfo.suffix().toLower();
    track.fileSize = fileInfo.size();
    track.lastModified = fileInfo.lastModified().toString(Qt::ISODate);
    track.title = QString::fromStdString(tag->title().to8Bit(true));
    track.artist = QString::fromStdString(tag->artist().to8Bit(true));
    track.album = QString::fromStdString(tag->album().to8Bit(true));
    track.genre = QString::fromStdString(tag->genre().to8Bit(true));
    track.year = static_cast<int>(tag->year());
    track.trackNumber = static_cast<int>(tag->track());

    if (properties) {
        track.durationMs = properties->lengthInMilliseconds();
    }

    if (track.title.isEmpty()) {
        track.title = fileInfo.completeBaseName();
    }

    track.coverImage = extractCoverImage(filePath);

    QSqlQuery query(database_);

    query.prepare(R"(
        INSERT INTO music_tracks (
            source_id,
            file_path,
            file_name,
            file_extension,
            file_size,
            last_modified,
            title,
            artist,
            album,
            cover_image,
            genre,
            year,
            track_number,
            duration_ms,
            is_available,
            last_scanned
        )
        VALUES (
            :source_id,
            :file_path,
            :file_name,
            :file_extension,
            :file_size,
            :last_modified,
            :title,
            :artist,
            :album,
            :cover_image,
            :genre,
            :year,
            :track_number,
            :duration_ms,
            1,
            CURRENT_TIMESTAMP
        )
        ON CONFLICT(file_path) DO UPDATE SET
            source_id = excluded.source_id,
            file_name = excluded.file_name,
            file_extension = excluded.file_extension,
            file_size = excluded.file_size,
            last_modified = excluded.last_modified,
            title = excluded.title,
            artist = excluded.artist,
            album = excluded.album,
            cover_image = CASE
                WHEN length(excluded.cover_image) > 0
                THEN excluded.cover_image
                ELSE music_tracks.cover_image
            END,
            genre = excluded.genre,
            year = excluded.year,
            track_number = excluded.track_number,
            duration_ms = excluded.duration_ms,
            is_available = 1,
            last_scanned = CURRENT_TIMESTAMP
    )");

    query.bindValue(":source_id", track.sourceId);
    query.bindValue(":file_path", track.filePath);
    query.bindValue(":file_name", track.fileName);
    query.bindValue(":file_extension", track.fileExtension);
    query.bindValue(":file_size", track.fileSize);
    query.bindValue(":last_modified", track.lastModified);
    query.bindValue(":title", track.title);
    query.bindValue(":artist", track.artist);
    query.bindValue(":album", track.album);
    query.bindValue(":cover_image", track.coverImage);
    query.bindValue(":genre", track.genre);
    query.bindValue(":year", track.year > 0 ? QVariant(track.year) : QVariant());
    query.bindValue(":track_number", track.trackNumber > 0 ? QVariant(track.trackNumber) : QVariant());
    query.bindValue(":duration_ms", track.durationMs);

    if (!query.exec()) {
        if (errorMessage) {
            *errorMessage = query.lastError().text();
        }
        return false;
    }

    return true;
}

QList<MusicTrack> MusicManager::getAllTracks(QString *errorMessage)
{
    QList<MusicTrack> tracks;

    QSqlQuery query(database_);

    if (!query.exec(R"(
        SELECT
            id,
            source_id,
            file_path,
            file_name,
            file_extension,
            file_size,
            last_modified,
            title,
            artist,
            album,
            album_artist,
            genre,
            year,
            track_number,
            duration_ms,
            is_favorite,
            is_played,
            is_available,
            cover_image
        FROM music_tracks
        WHERE is_available = 1
        ORDER BY artist COLLATE NOCASE, album COLLATE NOCASE, track_number
    )")) {
        if (errorMessage) {
            *errorMessage = query.lastError().text();
        }
        return tracks;
    }

    while (query.next()) {
        MusicTrack track;

        track.id = query.value("id").toInt();
        track.sourceId = query.value("source_id").toInt();
        track.filePath = query.value("file_path").toString();
        track.fileName = query.value("file_name").toString();
        track.fileExtension = query.value("file_extension").toString();
        track.fileSize = query.value("file_size").toLongLong();
        track.lastModified = query.value("last_modified").toString();
        track.title = query.value("title").toString();
        track.artist = query.value("artist").toString();
        track.album = query.value("album").toString();
        track.albumArtist = query.value("album_artist").toString();
        track.genre = query.value("genre").toString();
        track.year = query.value("year").toInt();
        track.trackNumber = query.value("track_number").toInt();
        track.durationMs = query.value("duration_ms").toInt();
        track.isFavorite = query.value("is_favorite").toBool();
        track.isPlayed = query.value("is_played").toBool();
        track.isAvailable = query.value("is_available").toBool();
        track.coverImage = query.value("cover_image").toByteArray();

        tracks.append(track);
    }
    return tracks;
}
