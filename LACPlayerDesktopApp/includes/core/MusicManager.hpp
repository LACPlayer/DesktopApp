#ifndef MUSICMANAGER_HPP
#define MUSICMANAGER_HPP

#include <QByteArray>
#include <QSqlDatabase>
#include <QString>
#include <QList>

struct MusicTrack
{
    int id = 0;
    int sourceId = 0;
    QString filePath;
    QString fileExtension;
    qint64 fileSize = 0;
    QString lastModified;
    QString title;
    QString artist;
    QString album;
    QString albumArtist;
    QString genre;
    QString coverPath;
    QString dateAdded;
    QString lastPlayed;
    int year = 0;
    int trackNumber = 0;
    int durationMs = 0;
    bool isFavorite = false;
    int playCount = 0;
};

struct MusicScanReport
{
    int added = 0;
    int updated = 0;
    int unchanged = 0;
    int removed = 0;
    qint64 elapsedMs = 0;
};

struct LyricLine { qint64 timeMs = -1; QString text; };
struct MusicPlaylist { int id = 0; QString name; int trackCount = 0; };

class MusicManager
{
public:
    explicit MusicManager(const QSqlDatabase &database, const QString &coverCacheDir = QString());
    bool addMusicSource(const QString &folderPath, QString *errorMessage = nullptr);
    bool scanAllSources(QString *errorMessage = nullptr, MusicScanReport *report = nullptr,
                        bool forceRefresh = false);
    bool scanSource(const QString &folderPath, QString *errorMessage = nullptr,
                    MusicScanReport *report = nullptr, bool forceRefresh = false);
    QList<MusicTrack> getAllTracks(int userId = 0, QString *errorMessage = nullptr) const;
    QList<LyricLine> lyrics(int trackId) const;
    static QList<LyricLine> parseLyrics(const QString &text);
    bool setFavorite(int userId, int trackId, bool favorite);
    bool setPlayed(int userId, int trackId, bool played);
    bool recordPlay(int userId, int trackId);
    bool saveResume(int userId, int trackId, qint64 positionMs);
    bool loadResume(int userId, int &trackId, qint64 &positionMs) const;
    QList<MusicPlaylist> playlists(int userId) const;
    QList<int> playlistTrackIds(int playlistId) const;
    int createPlaylist(int userId, const QString &name, QString *errorMessage = nullptr);
    bool deletePlaylist(int userId, int playlistId);
    bool addToPlaylist(int playlistId, int trackId);
    bool removeFromPlaylist(int playlistId, int trackId);

private:
    QString cacheCover(const QByteArray &imageData) const;
    bool execUserTrack(const QString &sql, int userId, int trackId);
    QSqlDatabase database_;
    QString coverCacheDir_;
};

#endif
