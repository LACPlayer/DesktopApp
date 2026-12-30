#ifndef PODCASTFEEDPARSER_HPP
#define PODCASTFEEDPARSER_HPP

#include <QByteArray>
#include <QList>
#include <QString>

struct PodcastEpisode
{
    QString guid;
    QString title;
    QString description;
    QString audioUrl;
    QString imageUrl;
    QString publicationDate;
    QString duration;
    int id = -1;
    bool isDownloaded = false;
    QString localFilePath;
};

struct PodcastFeed
{
    QString feedUrl;
    QString title;
    QString description;
    QString author;
    QString imageUrl;
    int id = -1;

    QList<PodcastEpisode> episodes;
};

class PodcastFeedParser
{
public:

    auto parse(const QByteArray& xmlData, PodcastFeed& feed, QString& errorMessage) -> bool;
};

#endif
