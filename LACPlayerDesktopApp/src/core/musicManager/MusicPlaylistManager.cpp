#include "core/musicManager/MusicPlaylistManager.hpp"

#include <QSqlError>
#include <QSqlQuery>
#include <QVariant>

MusicPlaylistManager::MusicPlaylistManager(
    const QSqlDatabase& database
)
    : database_(database)
{
}

auto MusicPlaylistManager::playlists(
    int userId
) const -> QList<MusicPlaylist>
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

    if (query.exec())
    {
        while (query.next())
        {
            result.append(
                {query.value(0).toInt(), query.value(1).toString(), query.value(2).toInt()}
            );
        }
    }

    return result;
}

auto MusicPlaylistManager::playlistTrackIds(
    int playlistId
) const -> QList<int>
{
    QList<int> ids;
    QSqlQuery query(database_);

    query.prepare(
        "SELECT track_id FROM music_playlist_tracks WHERE playlist_id = :id ORDER BY position"
    );
    query.bindValue(":id", playlistId);

    if (query.exec())
    {
        while (query.next())
        {
            ids.append(query.value(0).toInt());
        }
    }

    return ids;
}

auto MusicPlaylistManager::createPlaylist(
    int userId, const QString& name, QString* errorMessage
) -> int
{
    const QString trimmed = name.trimmed();

    if (trimmed.isEmpty())
    {
        if (errorMessage)
        {
            *errorMessage = "Please enter a playlist name.";
        }
        return 0;
    }

    QSqlQuery query(database_);
    query.prepare("INSERT INTO music_playlists (user_id, name) VALUES (:user, :name)");
    query.bindValue(":user", userId);
    query.bindValue(":name", trimmed);

    if (!query.exec())
    {
        if (errorMessage)
        {
            *errorMessage = QString("A playlist named \"%1\" already exists.").arg(trimmed);
        }
        return 0;
    }

    return query.lastInsertId().toInt();
}

auto MusicPlaylistManager::deletePlaylist(
    int userId, int playlistId
) -> bool
{
    QSqlQuery query(database_);
    query.prepare("DELETE FROM music_playlists WHERE id = :id AND user_id = :user");
    query.bindValue(":id", playlistId);
    query.bindValue(":user", userId);
    return query.exec();
}

auto MusicPlaylistManager::addToPlaylist(
    int playlistId, int trackId
) -> bool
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

auto MusicPlaylistManager::removeFromPlaylist(
    int playlistId, int trackId
) -> bool
{
    QSqlQuery query(database_);
    query.prepare(
        "DELETE FROM music_playlist_tracks WHERE playlist_id = :playlist AND track_id = :track"
    );
    query.bindValue(":playlist", playlistId);
    query.bindValue(":track", trackId);
    return query.exec();
}
