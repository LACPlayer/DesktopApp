#ifndef PODCASTMANAGER_HPP
#define PODCASTMANAGER_HPP

#include <QSqlDatabase>
#include <QString>
#include <QList>

#include "PodcastFeedParser.hpp"

class PodcastManager
{
public:
    explicit PodcastManager(QSqlDatabase &database);
    bool subscribePodcast(const PodcastFeed &feed, QString *errorMessage = nullptr);
    bool updatePodcast(const PodcastFeed &feed, QString *errorMessage = nullptr);
    bool unsubscribePodcast(int podcastId, QString *errorMessage = nullptr);
    QList<PodcastFeed> getPodcasts(QString *errorMessage = nullptr);

private:
    QSqlDatabase database_;
    bool saveEpisodes(int podcastId, const QList<PodcastEpisode> &episodes, QString *errorMessage = nullptr);
};

#endif