#ifndef MUSICMANAGER_HPP
#define MUSICMANAGER_HPP

#include <QSqlDatabase>
#include <QString>
#include <QList>

struct MusicTrack
{
    int id = 0;
    int sourceId = 0;
    QString filePath;
    QString fileName;
    QString fileExtension;
    qint64 fileSize = 0;
    QString lastModified;
    QString title;
    QString artist;
    QString album;
    QString albumArtist;
    QString genre;
    int year = 0;
    int trackNumber = 0;
    int durationMs = 0;
    bool isFavorite = false;
    bool isPlayed = false;
    bool isAvailable = true;
};

class MusicManager
{
public:
    explicit MusicManager(QSqlDatabase &database);
    bool addMusicSource(const QString &folderPath, QString *errorMessage = nullptr);
    bool scanAllSources(QString *errorMessage = nullptr);
    bool scanSource(const QString &folderPath, QString *errorMessage = nullptr);
    QList<MusicTrack> getAllTracks(QString *errorMessage = nullptr);

private:
    bool scanTrack(
        int sourceId,
        const QString &filePath,
        QString *errorMessage = nullptr
    );

    QSqlDatabase database_;
};

#endif
