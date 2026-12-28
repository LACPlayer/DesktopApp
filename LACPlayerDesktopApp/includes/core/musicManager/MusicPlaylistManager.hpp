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

    auto playlists(int userId) const -> QList<MusicPlaylist>;
    auto playlistTrackIds(int playlistId) const -> QList<int>;
    auto createPlaylist(int userId, const QString& name, QString* errorMessage = nullptr) -> int;
    auto deletePlaylist(int userId, int playlistId) -> bool;
    auto addToPlaylist(int playlistId, int trackId) -> bool;
    auto removeFromPlaylist(int playlistId, int trackId) -> bool;

private:

    QSqlDatabase database_;
};

#endif
