#include "../../includes/core/MusicManager.hpp"

#include <QCryptographicHash>
#include <QBuffer>
#include <QImage>
#include <QSaveFile>
#include <QDateTime>
#include <QDir>
#include <QDirIterator>
#include <QElapsedTimer>
#include <QFile>
#include <QFileInfo>
#include <QHash>
#include <QRegularExpression>
#include <QSet>
#include <QSqlError>
#include <QSqlQuery>
#include <QStandardPaths>
#include <QVariant>
#include <algorithm>
#include <taglib/attachedpictureframe.h>
#include <taglib/audioproperties.h>
#include <taglib/fileref.h>
#include <taglib/flacfile.h>
#include <taglib/flacpicture.h>
#include <taglib/id3v2tag.h>
#include <taglib/mp4coverart.h>
#include <taglib/mp4file.h>
#include <taglib/mp4tag.h>
#include <taglib/mpegfile.h>
#include <taglib/opusfile.h>
#include <taglib/tag.h>
#include <taglib/tpropertymap.h>
#include <taglib/vorbisfile.h>
#include <taglib/xiphcomment.h>

namespace
{
const QStringList kAudioExtensions = {
    "mp3", "flac", "m4a", "mp4", "wav", "ogg", "oga", "opus", "aac", "wma", "aiff", "aif"
};

const QStringList kFolderCoverNames = {
    "cover.jpg", "cover.png", "folder.jpg", "folder.png", "front.jpg", "front.png", "album.jpg"
};

bool isAudioFile(const QString &path)
{
    return kAudioExtensions.contains(QFileInfo(path).suffix().toLower());
}

struct TagPath
{
#ifdef Q_OS_WIN
    explicit TagPath(const QString &path) : path_(path) {}
    TagLib::FileName get() const { return reinterpret_cast<const wchar_t *>(path_.utf16()); }
    QString path_;
#else
    explicit TagPath(const QString &path) : path_(QFile::encodeName(path)) {}
    TagLib::FileName get() const { return path_.constData(); }
    QByteArray path_;
#endif
};

QString toQString(const TagLib::String &value)
{
    return QString::fromUtf8(value.toCString(true)).trimmed();
}

QByteArray toByteArray(const TagLib::ByteVector &data)
{
    return QByteArray(data.data(), static_cast<qsizetype>(data.size()));
}

QByteArray firstXiphPicture(TagLib::Ogg::XiphComment *comment)
{
    if (!comment || comment->pictureList().isEmpty())
        return {};
    return toByteArray(comment->pictureList().front()->data());
}

QByteArray embeddedCover(TagLib::File *file)
{
    if (auto *mpeg = dynamic_cast<TagLib::MPEG::File *>(file)) {
        if (!mpeg->ID3v2Tag())
            return {};
        const auto frames = mpeg->ID3v2Tag()->frameList("APIC");
        if (frames.isEmpty())
            return {};
        auto *picture = dynamic_cast<TagLib::ID3v2::AttachedPictureFrame *>(frames.front());
        return picture ? toByteArray(picture->picture()) : QByteArray();
    }

    if (auto *flac = dynamic_cast<TagLib::FLAC::File *>(file)) {
        const auto pictures = flac->pictureList();
        return pictures.isEmpty() ? QByteArray() : toByteArray(pictures.front()->data());
    }

    if (auto *mp4 = dynamic_cast<TagLib::MP4::File *>(file)) {
        if (!mp4->tag() || !mp4->tag()->contains("covr"))
            return {};
        const auto covers = mp4->tag()->item("covr").toCoverArtList();
        return covers.isEmpty() ? QByteArray() : toByteArray(covers.front().data());
    }

    if (auto *vorbis = dynamic_cast<TagLib::Ogg::Vorbis::File *>(file))
        return firstXiphPicture(vorbis->tag());

    if (auto *opus = dynamic_cast<TagLib::Ogg::Opus::File *>(file))
        return firstXiphPicture(opus->tag());

    return {};
}

QByteArray folderCover(const QString &folderPath)
{
    const QDir folder(folderPath);
    const QStringList candidates = folder.entryList(kFolderCoverNames, QDir::Files);

    if (candidates.isEmpty())
        return {};

    QFile file(folder.filePath(candidates.first()));
    return file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray();
}

struct ScannedFile
{
    MusicTrack track;
    QByteArray cover;
    QString lyrics;
};

bool readTrack(const QString &path, ScannedFile &out)
{
    const TagPath tagPath(path);
    TagLib::FileRef fileRef(tagPath.get());

    if (fileRef.isNull())
        return false;

    MusicTrack &track = out.track;
    track.filePath = path;

    if (TagLib::Tag *tag = fileRef.tag()) {
        track.title = toQString(tag->title());
        track.artist = toQString(tag->artist());
        track.album = toQString(tag->album());
        track.genre = toQString(tag->genre());
        track.year = static_cast<int>(tag->year());
        track.trackNumber = static_cast<int>(tag->track());
    }

    const TagLib::PropertyMap properties = fileRef.file()->properties();
    const auto firstValue = [&properties](const char *key) {
        if (!properties.contains(key))
            return QString();
        const TagLib::StringList values = properties[key];
        return values.isEmpty() ? QString() : toQString(values.front());
    };

    track.albumArtist = firstValue("ALBUMARTIST");
    out.lyrics = firstValue("LYRICS");

    if (TagLib::AudioProperties *audio = fileRef.audioProperties())
        track.durationMs = audio->lengthInMilliseconds();

    if (track.title.isEmpty())
        track.title = QFileInfo(path).completeBaseName();

    out.cover = embeddedCover(fileRef.file());
    return true;
}

bool run(QSqlQuery &query, QString *errorMessage)
{
    if (query.exec())
        return true;
    if (errorMessage)
        *errorMessage = query.lastError().text();
    return false;
}

void setError(QString *errorMessage, const QString &text)
{
    if (errorMessage)
        *errorMessage = text;
}

QVariant nullIfEmpty(const QString &value)
{
    return value.isEmpty() ? QVariant() : QVariant(value);
}

QVariant nullIfZero(int value)
{
    return value > 0 ? QVariant(value) : QVariant();
}
}

MusicManager::MusicManager(const QSqlDatabase &database, const QString &coverCacheDir)
    : database_(database),
      coverCacheDir_(coverCacheDir.isEmpty()
          ? QStandardPaths::writableLocation(QStandardPaths::CacheLocation) + "/covers"
          : coverCacheDir)
{
}

bool MusicManager::addMusicSource(const QString &folderPath, QString *errorMessage)
{
    const QFileInfo folder(folderPath);

    if (!folder.isDir() || !folder.isReadable()) {
        setError(errorMessage, QString("The music folder is not accessible: %1").arg(folderPath));
        return false;
    }

    QSqlQuery query(database_);
    query.prepare("INSERT OR IGNORE INTO music_sources (folder_path) VALUES (:path)");
    query.bindValue(":path", folder.canonicalFilePath());

    return run(query, errorMessage) && scanSource(folder.canonicalFilePath(), errorMessage);
}

bool MusicManager::scanAllSources(QString *errorMessage, MusicScanReport *report, bool forceRefresh)
{
    QSqlQuery query(database_);

    if (!query.exec("SELECT folder_path FROM music_sources")) {
        setError(errorMessage, query.lastError().text());
        return false;
    }

    QStringList sources;
    while (query.next())
        sources << query.value(0).toString();
    query.finish();

    QStringList errors;

    for (const QString &source : sources) {
        QString error;
        if (!scanSource(source, &error, report, forceRefresh))
            errors << error;
    }

    if (!errors.isEmpty())
        setError(errorMessage, errors.join('\n'));

    return errors.isEmpty();
}

bool MusicManager::scanSource(const QString &folderPath, QString *errorMessage, MusicScanReport *report, bool forceRefresh)
{
    QElapsedTimer timer;
    timer.start();

    const QFileInfo folder(folderPath);
    const QString root = folder.canonicalFilePath();

    if (root.isEmpty() || !folder.isDir() || !folder.isReadable()) {
        setError(errorMessage, QString("The music source is not reachable: %1").arg(folderPath));
        return false;
    }

    QSqlQuery query(database_);
    query.prepare("SELECT id FROM music_sources WHERE folder_path = :path");
    query.bindValue(":path", root);

    if (!run(query, errorMessage))
        return false;

    if (!query.next()) {
        setError(errorMessage, QString("Unknown music source: %1").arg(root));
        return false;
    }

    const int sourceId = query.value(0).toInt();

    struct Known { qint64 size; QString modified; bool available; };
    QHash<QString, Known> known;

    query.prepare("SELECT file_path, file_size, last_modified, is_available "
                  "FROM music_tracks WHERE source_id = :id");
    query.bindValue(":id", sourceId);

    if (!run(query, errorMessage))
        return false;

    while (query.next()) {
        known.insert(query.value(0).toString(),
                     {query.value(1).toLongLong(), query.value(2).toString(), query.value(3).toBool()});
    }
    query.finish();

    QSqlQuery upsert(database_);
    upsert.prepare(R"(
        INSERT INTO music_tracks (
            source_id, file_path, file_name, file_extension, file_size, last_modified,
            title, artist, album, album_artist, genre, year, track_number, duration_ms,
            cover_path, lyrics, is_available, last_scanned)
        VALUES (
            :source_id, :file_path, :file_name, :file_extension, :file_size, :last_modified,
            :title, :artist, :album, :album_artist, :genre, :year, :track_number, :duration_ms,
            :cover_path, :lyrics, 1, CURRENT_TIMESTAMP)
        ON CONFLICT(file_path) DO UPDATE SET
            source_id = excluded.source_id,
            file_name = excluded.file_name,
            file_extension = excluded.file_extension,
            file_size = excluded.file_size,
            last_modified = excluded.last_modified,
            title = excluded.title,
            artist = excluded.artist,
            album = excluded.album,
            album_artist = excluded.album_artist,
            genre = excluded.genre,
            year = excluded.year,
            track_number = excluded.track_number,
            duration_ms = excluded.duration_ms,
            cover_path = excluded.cover_path,
            lyrics = excluded.lyrics,
            is_available = 1,
            last_scanned = CURRENT_TIMESTAMP
    )");

    QSqlQuery setAvailable(database_);
    setAvailable.prepare("UPDATE music_tracks SET is_available = :available WHERE file_path = :path");

    MusicScanReport local;
    QHash<QString, QString> folderCovers;
    QSet<QString> seen;

    if (!database_.transaction()) {
        setError(errorMessage, database_.lastError().text());
        return false;
    }
    QDirIterator iterator(root, QDir::Files | QDir::Readable, QDirIterator::Subdirectories);

    while (iterator.hasNext()) {
        const QFileInfo info(iterator.next());

        if (!isAudioFile(info.filePath()))
            continue;

        const QString path = info.canonicalFilePath();
        const QString modified = info.lastModified().toString(Qt::ISODate);
        seen.insert(path);

        const auto previous = known.constFind(path);
        const bool isNew = previous == known.cend();

        if (!forceRefresh && !isNew && previous->size == info.size() && previous->modified == modified) {
            if (!previous->available) {
                setAvailable.bindValue(":available", 1);
                setAvailable.bindValue(":path", path);
                if (!setAvailable.exec()) {
                    setError(errorMessage, setAvailable.lastError().text());
                    database_.rollback();
                    return false;
                }
            }
            ++local.unchanged;
            continue;
        }

        ScannedFile file;
        if (!readTrack(path, file))
            continue;

        QString coverPath = cacheCover(file.cover);
        if (coverPath.isEmpty()) {
            const QString dir = info.absolutePath();
            if (!folderCovers.contains(dir))
                folderCovers.insert(dir, cacheCover(folderCover(dir)));
            coverPath = folderCovers.value(dir);
        }

        if (coverPath.isEmpty()) {
            QSqlQuery oldCover(database_);
            oldCover.prepare("SELECT cover_path, cover_image FROM music_tracks WHERE file_path = :path");
            oldCover.bindValue(":path", path);
            if (oldCover.exec() && oldCover.next()) {
                const QString previousCover = oldCover.value(0).toString();
                if (!previousCover.isEmpty() && !QImage(previousCover).isNull())
                    coverPath = previousCover;
                else
                    coverPath = cacheCover(oldCover.value(1).toByteArray());
            }
        }

        const auto textOrEmpty = [](const QString &value) -> QString {
            return value.isNull() ? QStringLiteral("") : value;
        };

        const MusicTrack &track = file.track;
        upsert.bindValue(":source_id", sourceId);
        upsert.bindValue(":file_path", path);
        upsert.bindValue(":file_name", info.fileName());
        upsert.bindValue(":file_extension", info.suffix().toLower());
        upsert.bindValue(":file_size", info.size());
        upsert.bindValue(":last_modified", modified);
        upsert.bindValue(":title", textOrEmpty(track.title));
        upsert.bindValue(":artist", textOrEmpty(track.artist));
        upsert.bindValue(":album", textOrEmpty(track.album));
        upsert.bindValue(":album_artist", textOrEmpty(track.albumArtist));
        upsert.bindValue(":genre", textOrEmpty(track.genre));
        upsert.bindValue(":year", nullIfZero(track.year));
        upsert.bindValue(":track_number", nullIfZero(track.trackNumber));
        upsert.bindValue(":duration_ms", track.durationMs);
        upsert.bindValue(":cover_path", nullIfEmpty(coverPath));
        upsert.bindValue(":lyrics", nullIfEmpty(file.lyrics));

        if (!upsert.exec()) {
            setError(errorMessage, upsert.lastError().text());
            database_.rollback();
            return false;
        }

        isNew ? ++local.added : ++local.updated;
    }

    for (auto it = known.cbegin(); it != known.cend(); ++it) {
        if (it->available && !seen.contains(it.key())) {
            setAvailable.bindValue(":available", 0);
            setAvailable.bindValue(":path", it.key());
            if (!setAvailable.exec()) {
                setError(errorMessage, setAvailable.lastError().text());
                database_.rollback();
                return false;
            }
            ++local.removed;
        }
    }

    if (!database_.commit()) {
        setError(errorMessage, database_.lastError().text());
        database_.rollback();
        return false;
    }

    if (report) {
        report->added += local.added;
        report->updated += local.updated;
        report->unchanged += local.unchanged;
        report->removed += local.removed;
        report->elapsedMs += timer.elapsed();
    }

    return true;
}

QString MusicManager::cacheCover(const QByteArray &imageData) const
{
    if (imageData.isEmpty())
        return {};

    const QImage image = QImage::fromData(imageData);
    if (image.isNull())
        return {};

    QByteArray png;
    QBuffer buffer(&png);
    if (!buffer.open(QIODevice::WriteOnly) || !image.save(&buffer, "PNG"))
        return {};

    const QString hash = QString::fromLatin1(
        QCryptographicHash::hash(png, QCryptographicHash::Sha256).toHex());
    const QString path = QString("%1/%2.png").arg(coverCacheDir_, hash);
    if (QFileInfo::exists(path) && !QImage(path).isNull())
        return path;

    if (!QDir().mkpath(coverCacheDir_))
        return {};
    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly) || file.write(png) != png.size() || !file.commit())
        return {};
    return path;
}

QList<MusicTrack> MusicManager::getAllTracks(int userId, QString *errorMessage) const
{
    QList<MusicTrack> tracks;
    QSqlQuery query(database_);

    query.prepare(R"(
        SELECT t.id, t.source_id, t.file_path, t.title, t.artist, t.album, t.album_artist,
               t.genre, t.year, t.track_number, t.duration_ms, t.cover_path, t.date_added,
               f.track_id IS NOT NULL AS favorite,
               COALESCE(h.play_count, 0) AS play_count,
               h.last_played
        FROM music_tracks t
        LEFT JOIN music_favorites f ON f.track_id = t.id AND f.user_id = :user1
        LEFT JOIN music_history h ON h.track_id = t.id AND h.user_id = :user2
        WHERE t.is_available = 1
        ORDER BY t.artist COLLATE NOCASE, t.album COLLATE NOCASE, t.track_number, t.title COLLATE NOCASE
    )");
    query.bindValue(":user1", userId);
    query.bindValue(":user2", userId);

    if (!run(query, errorMessage))
        return tracks;

    while (query.next()) {
        MusicTrack track;
        track.id = query.value("id").toInt();
        track.sourceId = query.value("source_id").toInt();
        track.filePath = query.value("file_path").toString();
        track.title = query.value("title").toString();
        track.artist = query.value("artist").toString();
        track.album = query.value("album").toString();
        track.albumArtist = query.value("album_artist").toString();
        track.genre = query.value("genre").toString();
        track.year = query.value("year").toInt();
        track.trackNumber = query.value("track_number").toInt();
        track.durationMs = query.value("duration_ms").toInt();
        track.coverPath = query.value("cover_path").toString();

        if (track.coverPath.isEmpty() || QImage(track.coverPath).isNull()) {
            QSqlQuery legacyCover(database_);
            legacyCover.prepare("SELECT cover_image FROM music_tracks WHERE id = :id");
            legacyCover.bindValue(":id", track.id);
            if (legacyCover.exec() && legacyCover.next())
                track.coverPath = cacheCover(legacyCover.value(0).toByteArray());
        }
        track.dateAdded = query.value("date_added").toString();
        track.isFavorite = query.value("favorite").toBool();
        track.playCount = query.value("play_count").toInt();
        track.lastPlayed = query.value("last_played").toString();
        tracks.append(track);
    }

    return tracks;
}

QList<LyricLine> MusicManager::lyrics(int trackId) const
{
    QSqlQuery query(database_);
    query.prepare("SELECT file_path, lyrics FROM music_tracks WHERE id = :id");
    query.bindValue(":id", trackId);

    if (!query.exec() || !query.next())
        return {};

    QString text = query.value(1).toString();

    if (text.trimmed().isEmpty()) {
        const QFileInfo info(query.value(0).toString());

        for (const char *suffix : {"lrc", "txt"}) {
            QFile file(info.dir().filePath(info.completeBaseName() + '.' + QLatin1String(suffix)));
            if (file.open(QIODevice::ReadOnly | QIODevice::Text)) {
                text = QString::fromUtf8(file.readAll());
                break;
            }
        }
    }

    return parseLyrics(text);
}

QList<LyricLine> MusicManager::parseLyrics(const QString &text)
{
    static const QRegularExpression timestamp(R"(^\[(\d+):(\d{1,2})(?:[.:](\d{1,3}))?\])");
    static const QRegularExpression metadata(R"(^\[[A-Za-z]+:.*\]$)");

    QList<LyricLine> lines;
    bool synced = false;

    for (QString line : text.split('\n')) {
        line = line.trimmed();
        QList<qint64> times;

        for (auto match = timestamp.match(line); match.hasMatch(); match = timestamp.match(line)) {
            const QString fraction = match.captured(3).leftJustified(3, '0');
            times << match.captured(1).toLongLong() * 60000
                   + match.captured(2).toLongLong() * 1000
                   + fraction.toLongLong();
            line = line.mid(match.capturedLength()).trimmed();
        }

        if (!times.isEmpty()) {
            synced = true;
            for (qint64 time : times)
                lines.append({time, line});
        } else if (!metadata.match(line).hasMatch()) {
            lines.append({-1, line});
        }
    }

    if (synced) {
        lines.removeIf([](const LyricLine &l) { return l.timeMs < 0; });
        std::stable_sort(lines.begin(), lines.end(),
                         [](const LyricLine &a, const LyricLine &b) { return a.timeMs < b.timeMs; });
    }

    while (!lines.isEmpty() && lines.first().text.isEmpty())
        lines.removeFirst();
    while (!lines.isEmpty() && lines.last().text.isEmpty())
        lines.removeLast();

    return lines;
}

bool MusicManager::execUserTrack(const QString &sql, int userId, int trackId)
{
    QSqlQuery query(database_);
    query.prepare(sql);
    query.bindValue(":user", userId);
    query.bindValue(":track", trackId);
    return query.exec();
}

bool MusicManager::setFavorite(int userId, int trackId, bool favorite)
{
    return execUserTrack(favorite
        ? "INSERT OR IGNORE INTO music_favorites (user_id, track_id) VALUES (:user, :track)"
        : "DELETE FROM music_favorites WHERE user_id = :user AND track_id = :track",
        userId, trackId);
}

bool MusicManager::setPlayed(int userId, int trackId, bool played)
{
    return execUserTrack(played
        ? "INSERT OR IGNORE INTO music_history (user_id, track_id, play_count, last_played) "
          "VALUES (:user, :track, 1, CURRENT_TIMESTAMP)"
        : "DELETE FROM music_history WHERE user_id = :user AND track_id = :track",
        userId, trackId);
}

bool MusicManager::recordPlay(int userId, int trackId)
{
    return execUserTrack(R"(
        INSERT INTO music_history (user_id, track_id, play_count, last_played)
        VALUES (:user, :track, 1, CURRENT_TIMESTAMP)
        ON CONFLICT(user_id, track_id) DO UPDATE SET
            play_count = play_count + 1,
            last_played = CURRENT_TIMESTAMP
    )", userId, trackId);
}

bool MusicManager::saveResume(int userId, int trackId, qint64 positionMs)
{
    QSqlQuery query(database_);
    query.prepare("INSERT OR REPLACE INTO music_resume (user_id, track_id, position_ms, updated_at) "
                  "VALUES (:user, :track, :position, CURRENT_TIMESTAMP)");
    query.bindValue(":user", userId);
    query.bindValue(":track", trackId);
    query.bindValue(":position", positionMs);
    return query.exec();
}

bool MusicManager::loadResume(int userId, int &trackId, qint64 &positionMs) const
{
    QSqlQuery query(database_);
    query.prepare("SELECT track_id, position_ms FROM music_resume WHERE user_id = :user");
    query.bindValue(":user", userId);

    if (!query.exec() || !query.next())
        return false;

    trackId = query.value(0).toInt();
    positionMs = query.value(1).toLongLong();
    return true;
}

QList<MusicPlaylist> MusicManager::playlists(int userId) const
{
    QList<MusicPlaylist> result;
    QSqlQuery query(database_);

    query.prepare(R"(
        SELECT p.id, p.name, COUNT(pt.track_id)
        FROM music_playlists p
        LEFT JOIN music_playlist_tracks pt ON pt.playlist_id = p.id
        WHERE p.user_id = :user
        GROUP BY p.id
        ORDER BY p.name COLLATE NOCASE
    )");
    query.bindValue(":user", userId);

    if (query.exec()) {
        while (query.next())
            result.append({query.value(0).toInt(), query.value(1).toString(), query.value(2).toInt()});
    }

    return result;
}

QList<int> MusicManager::playlistTrackIds(int playlistId) const
{
    QList<int> ids;
    QSqlQuery query(database_);

    query.prepare("SELECT track_id FROM music_playlist_tracks WHERE playlist_id = :id ORDER BY position");
    query.bindValue(":id", playlistId);

    if (query.exec()) {
        while (query.next())
            ids.append(query.value(0).toInt());
    }

    return ids;
}

int MusicManager::createPlaylist(int userId, const QString &name, QString *errorMessage)
{
    const QString trimmed = name.trimmed();

    if (trimmed.isEmpty()) {
        setError(errorMessage, "Please enter a playlist name.");
        return 0;
    }

    QSqlQuery query(database_);
    query.prepare("INSERT INTO music_playlists (user_id, name) VALUES (:user, :name)");
    query.bindValue(":user", userId);
    query.bindValue(":name", trimmed);

    if (!query.exec()) {
        setError(errorMessage, QString("A playlist named \"%1\" already exists.").arg(trimmed));
        return 0;
    }

    return query.lastInsertId().toInt();
}

bool MusicManager::deletePlaylist(int userId, int playlistId)
{
    QSqlQuery query(database_);
    query.prepare("DELETE FROM music_playlists WHERE id = :id AND user_id = :user");
    query.bindValue(":id", playlistId);
    query.bindValue(":user", userId);
    return query.exec();
}

bool MusicManager::addToPlaylist(int playlistId, int trackId)
{
    QSqlQuery query(database_);
    query.prepare(R"(
        INSERT OR IGNORE INTO music_playlist_tracks (playlist_id, track_id, position)
        SELECT :playlist, :track, COALESCE(MAX(position), 0) + 1
        FROM music_playlist_tracks WHERE playlist_id = :playlist2
    )");
    query.bindValue(":playlist", playlistId);
    query.bindValue(":track", trackId);
    query.bindValue(":playlist2", playlistId);
    return query.exec();
}

bool MusicManager::removeFromPlaylist(int playlistId, int trackId)
{
    QSqlQuery query(database_);
    query.prepare("DELETE FROM music_playlist_tracks WHERE playlist_id = :playlist AND track_id = :track");
    query.bindValue(":playlist", playlistId);
    query.bindValue(":track", trackId);
    return query.exec();
}
