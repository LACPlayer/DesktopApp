#ifndef MUSICPLAYLISTMANAGER_HPP
#define MUSICPLAYLISTMANAGER_HPP

#include "MusicStruct.hpp"

#include <QList>
#include <QSqlDatabase>
#include <QString>

class MusicPlaylistManager
{
public:

    explicit MusicPlaylistManager(const QSqlDatabase& database);

    QList<MusicPlaylist> playlists(int userId) const;
    QList<int> playlistTrackIds(int playlistId) const;
    int createPlaylist(int userId, const QString& name, QString* errorMessage = nullptr);
    bool deletePlaylist(int userId, int playlistId);
    bool addToPlaylist(int playlistId, int trackId);
    bool removeFromPlaylist(int playlistId, int trackId);

private:

    QSqlDatabase database_;
};

#endif
