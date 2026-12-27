#ifndef MUSICPROFILEMANAGER_HPP
#define MUSICPROFILEMANAGER_HPP

#include <QSqlDatabase>
#include <QString>

class MusicProfileManager
{
public:

    explicit MusicProfileManager(const QSqlDatabase& database);

    bool setFavorite(int userId, int trackId, bool favorite);
    bool setPlayed(int userId, int trackId, bool played);
    bool recordPlay(int userId, int trackId);
    bool saveResume(int userId, int trackId, qint64 positionMs);
    bool loadResume(int userId, int& trackId, qint64& positionMs) const;

private:

    bool execUserTrack(const QString& sql, int userId, int trackId);
    QSqlDatabase database_;
};

#endif
