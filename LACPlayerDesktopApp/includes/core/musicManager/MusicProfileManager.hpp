#ifndef MUSICPROFILEMANAGER_HPP
#define MUSICPROFILEMANAGER_HPP

#include <QSqlDatabase>
#include <QString>

class MusicProfileManager
{
public:

    explicit MusicProfileManager(const QSqlDatabase& database);

    auto setFavorite(int userId, int trackId, bool favorite) -> bool;
    auto setPlayed(int userId, int trackId, bool played) -> bool;
    auto recordPlay(int userId, int trackId) -> bool;
    auto saveResume(int userId, int trackId, qint64 positionMs) -> bool;
    auto loadResume(int userId, int& trackId, qint64& positionMs) const -> bool;

private:

    auto execUserTrack(const QString& sql, int userId, int trackId) -> bool;
    QSqlDatabase database_;
};

#endif
