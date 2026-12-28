#ifndef PODCASTFEEDPARSER_HPP
#define PODCASTFEEDPARSER_HPP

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
};

struct PodcastFeed
{
    QString feedUrl;
    QString title;
    QString description;
    QString author;
    QString imageUrl;

    QList<PodcastEpisode> episodes;
};

class PodcastFeedParser
{
public:

    auto parse(const QByteArray& xmlData, PodcastFeed& feed, QString* errorMessage = nullptr) -> bool;
};

#endif
