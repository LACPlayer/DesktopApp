#ifndef MUSICSTRUCT_HPP
#define MUSICSTRUCT_HPP

#include <QString>
#include <QtGlobal>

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
    QString lyrics;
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

struct LyricLine
{
    qint64 timeMs = -1;
    QString text;
};

struct MusicPlaylist
{
    int id = 0;
    QString name;
    int trackCount = 0;
};

#endif
