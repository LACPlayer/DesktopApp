#include "core/musicManager/MusicManager.hpp"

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
#include <QtConcurrent/QtConcurrentRun>
#include <QUrl>
#include <QUuid>
#include <QVariantMap>
#include "core/musicManager/MusicUtils.hpp"

using MusicUtils::ScannedFile;
using MusicUtils::folderCover;
using MusicUtils::isAudioFile;
using MusicUtils::nullIfEmpty;
using MusicUtils::nullIfZero;
using MusicUtils::readTrack;
using MusicUtils::run;
using MusicUtils::setError;


MusicManager::MusicManager(const QSqlDatabase &database, const QString &coverCacheDir)
    : QObject(nullptr),
      database_(database),
      coverCacheDir_(coverCacheDir.isEmpty()
          ? QStandardPaths::writableLocation(QStandardPaths::CacheLocation)
                + "/covers"
          : coverCacheDir)
{
    connect(
        &scanWatcher_,
        &QFutureWatcher<QString>::finished,
        this,
        [this]() {
            const QString error = scanWatcher_.result();

            scanning_ = false;
            emit scanningChanged();

            const bool refreshed = refreshTracks();

            if (!error.isEmpty()) {
                emit notificationRequested("Scan Failed", error);
            } else if (refreshed) {
                emit notificationRequested(
                    "Scan Completed",
                    "Your music library has been successfully updated."
                );
            }
        }
    );
}

MusicManager::~MusicManager()
{
    scanWatcher_.waitForFinished();

    if (s_instance == this)
        s_instance = nullptr;
}

MusicManager *MusicManager::create(QQmlEngine *qmlEngine, QJSEngine *jsEngine)
{
    Q_UNUSED(qmlEngine);
    Q_UNUSED(jsEngine);

    QJSEngine::setObjectOwnership(s_instance, QJSEngine::CppOwnership);
    
    return s_instance;
}

void MusicManager::setInstance(MusicManager *instance)
{
    s_instance = instance;
}

QVariantList MusicManager::tracks() const
{
    return tracks_;
}

bool MusicManager::scanning() const
{
    return scanning_;
}

bool MusicManager::refreshTracks()
{
    if (scanning_)
        return false;

    QString error;
    const QList<MusicTrack> library = getAllTracks(0, &error);

    if (!error.isEmpty()) {
        emit notificationRequested("Music Library", error);
        return false;
    }

    QVariantList result;
    result.reserve(library.size());

    for (const MusicTrack &track : library) {
        const int seconds = qMax(0, track.durationMs) / 1000;

        const QString duration = QString("%1:%2")
            .arg(seconds / 60)
            .arg(seconds % 60, 2, 10, QLatin1Char('0'));

        const QString coverUrl = track.coverPath.isEmpty()
            ? QString()
            : QUrl::fromLocalFile(track.coverPath)
                  .toString(QUrl::FullyEncoded);

        QVariantMap item;
        item.insert("id", track.id);
        item.insert("title", track.title);
        item.insert("artist", track.artist);
        item.insert("album", track.album);
        item.insert("genre", track.genre);
        item.insert("duration", duration);
        item.insert("durationMs", track.durationMs);
        item.insert("filePath", track.filePath);
        item.insert("fileUrl", QUrl::fromLocalFile(track.filePath));
        item.insert("coverImageUrl", coverUrl);

        result.append(item);
    }
    tracks_ = result;
    emit tracksChanged();

    return true;
}

void MusicManager::scanMusic()
{
    if (scanning_)
        return;

    const QString databasePath = database_.databaseName();
    const QString coverDirectory = coverCacheDir_;

    scanning_ = true;
    emit scanningChanged();

    scanWatcher_.setFuture(QtConcurrent::run(
        [databasePath, coverDirectory]() -> QString {
            const QString connectionName =
                "music-scan-"
                + QUuid::createUuid().toString(QUuid::WithoutBraces);

            QString error;

            {
                QSqlDatabase scanDatabase =
                    QSqlDatabase::addDatabase("QSQLITE", connectionName);

                scanDatabase.setDatabaseName(databasePath);
                scanDatabase.setConnectOptions(
                    "QSQLITE_BUSY_TIMEOUT=5000"
                );

                if (!scanDatabase.open()) {
                    error = scanDatabase.lastError().text();
                } else {
                    const auto performScan = [&]() -> QString {
                        QSqlQuery query(scanDatabase);

                        if (!query.exec("PRAGMA foreign_keys = ON"))
                            return query.lastError().text();

                        if (!query.exec(
                                "SELECT COUNT(*) FROM music_sources"))
                            return query.lastError().text();

                        if (!query.next())
                            return QStringLiteral(
                                "Unable to read music sources."
                            );

                        if (query.value(0).toInt() == 0)
                            return QStringLiteral(
                                "No music folders have been configured."
                            );

                        query.finish();

                        MusicManager scanner(
                            scanDatabase,
                            coverDirectory
                        );

                        QString scanError;

                        if (!scanner.scanAllSources(
                                &scanError, nullptr, true)) {
                            return scanError.isEmpty()
                                ? QStringLiteral("Music scan failed.")
                                : scanError;
                        }

                        return {};
                    };

                    error = performScan();
                    scanDatabase.close();
                }
            }

            QSqlDatabase::removeDatabase(connectionName);
            return error;
        }
    ));
}

int MusicManager::trackIndexForSource(const QUrl &source) const
{
    if (source.isEmpty())
        return -1;

    for (qsizetype i = 0; i < tracks_.size(); ++i) {
        const QVariantMap track = tracks_.at(i).toMap();
        const QUrl trackUrl = track.value("fileUrl").toUrl();

        if (trackUrl == source)
            return static_cast<int>(i);
    }
    return -1;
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
