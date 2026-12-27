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

    auto addSeriesSource(const QString& folderPath, QString* errorMessage = nullptr) -> bool;
    auto scanAllSources(QString* errorMessage = nullptr) -> bool;
    auto scanSource(const QString& folderPath, QString* errorMessage = nullptr) -> bool;

    auto getAllSeries(QString* errorMessage = nullptr) -> QList<Series>;

private:

    auto scanEpisode(
        int seriesId,
        const QString& filePath,
        int seasonNumber,
        int episodeNumber,
        QString* errorMessage
    ) -> bool;

    QSqlDatabase database_;
};

#endif
