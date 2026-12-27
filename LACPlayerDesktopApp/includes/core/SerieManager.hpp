#ifndef SERIeMaNAGER_HPP
#define SERIeMaNAGER_HPP

#include <QList>
#include <QSqlDatabase>
#include <QString>

struct Series
{
    int id = 0;
    QString title;
    int seasonCount = 0;
    int episodeCount = 0;
};

class SerieManager
{
public:

    explicit SerieManager(QSqlDatabase& database);

    bool addSeriesSource(const QString& folderPath, QString* errorMessage = nullptr);
    bool scanAllSources(QString* errorMessage = nullptr);
    bool scanSource(const QString& folderPath, QString* errorMessage = nullptr);

    QList<Series> getAllSeries(QString* errorMessage = nullptr);

private:

    bool scanEpisode(
        int seriesId,
        const QString& filePath,
        int seasonNumber,
        int episodeNumber,
        QString* errorMessage
    );

    QSqlDatabase database_;
};

#endif
