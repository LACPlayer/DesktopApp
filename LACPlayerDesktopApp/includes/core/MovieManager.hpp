#ifndef MOVIEMANAGER_HPP
#define MOVIEMANAGER_HPP

#include <QList>
#include <QSqlDatabase>
#include <QString>
#include <QStringList>

struct Movie
{
    int id = 0;
    QString filePath;
    QString fileName;
    QString fileExtension;
    QString title;
    qint64 fileSize = 0;
    int year = 0;
    bool isFavorite = false;
    bool isWatched = false;
    bool isAvailable = true;
};

class MovieManager
{
public:

    explicit MovieManager(QSqlDatabase& database);

    auto addMovieSource(const QString& folderPath, QString* errorMessage = nullptr) -> bool;
    auto scanSource(const QString& folderPath, QString* errorMessage = nullptr) -> bool;
    auto scanAllSources(QString* errorMessage = nullptr) -> bool;

    auto getAllMovies(QString* errorMessage = nullptr) -> QList<Movie>;

private:

    QSqlDatabase database_;

    auto isVideoFile(const QString& filePath) const -> bool;
    auto saveMovie(
        int sourceId,
        const QString& filePath,
        const QString& scanToken,
        QString* errorMessage = nullptr
    ) -> bool;
};

#endif
