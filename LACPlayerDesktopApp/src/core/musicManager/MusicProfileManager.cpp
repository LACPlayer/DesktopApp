#include "core/musicManager/MusicProfileManager.hpp"

#include <QSqlError>
#include <QSqlQuery>
#include <QVariant>

MusicProfileManager::MusicProfileManager(
    const QSqlDatabase& database
)
    : database_(database)
{
}

auto MusicProfileManager::execUserTrack(
    const QString& sql, int userId, int trackId
) -> bool
{
    QSqlQuery query(database_);
    query.prepare(sql);
    query.bindValue(":user", userId);
    query.bindValue(":track", trackId);
    return query.exec();
}

auto MusicProfileManager::setFavorite(
    int userId, int trackId, bool favorite
) -> bool
{
    return execUserTrack(
        favorite
            ? "INSERT OR IGNORE INTO music_favorites (user_id, track_id) VALUES (:user, :track)"
            : "DELETE FROM music_favorites WHERE user_id = :user AND track_id = :track",
        userId,
        trackId
    );
}

auto MusicProfileManager::setPlayed(
    int userId, int trackId, bool played
) -> bool
{
    return execUserTrack(
        played ? "INSERT OR IGNORE INTO music_history (user_id, track_id, play_count, last_played) "
                 "VALUES (:user, :track, 1, CURRENT_TIMESTAMP)"
               : "DELETE FROM music_history WHERE user_id = :user AND track_id = :track",
        userId,
        trackId
    );
}

auto MusicProfileManager::recordPlay(
    int userId, int trackId
) -> bool
{
    return execUserTrack(
        R"(
        INSERT INTO music_history (user_id, track_id, play_count, last_played)
        VALUES (:user, :track, 1, CURRENT_TIMESTAMP)
        ON CONFLICT(user_id, track_id) DO UPDATE SET
            play_count = play_count + 1,
            last_played = CURRENT_TIMESTAMP
    )",
        userId,
        trackId
    );
}

auto MusicProfileManager::saveResume(
    int userId, int trackId, qint64 positionMs
) -> bool
{
    QSqlQuery query(database_);
    query.prepare(
        "INSERT OR REPLACE INTO music_resume (user_id, track_id, position_ms, updated_at) "
        "VALUES (:user, :track, :position, CURRENT_TIMESTAMP)"
    );
    query.bindValue(":user", userId);
    query.bindValue(":track", trackId);
    query.bindValue(":position", positionMs);
    return query.exec();
}

auto MusicProfileManager::loadResume(
    int userId, int& trackId, qint64& positionMs
) const -> bool
{
    QSqlQuery query(database_);
    query.prepare("SELECT track_id, position_ms FROM music_resume WHERE user_id = :user");
    query.bindValue(":user", userId);

    if (!query.exec() || !query.next())
    {
        return false;
    }

    trackId = query.value(0).toInt();
    positionMs = query.value(1).toLongLong();
    return true;
}
