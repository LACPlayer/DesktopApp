#ifndef PODCASTMANAGER_HPP
#define PODCASTMANAGER_HPP

#include "PodcastFeedParser.hpp"

#include <QList>
#include <QSqlDatabase>
#include <QString>

class PodcastManager
{
public:

    explicit PodcastManager(QSqlDatabase& database);
    auto subscribePodcast(const PodcastFeed& feed, QString* errorMessage = nullptr) -> bool;
    auto updatePodcast(const PodcastFeed& feed, QString* errorMessage = nullptr) -> bool;
    auto unsubscribePodcast(int podcastId, QString* errorMessage = nullptr) -> bool;
    auto getPodcasts(QString* errorMessage = nullptr) -> QList<PodcastFeed>;

private:

    QSqlDatabase database_;
    auto saveEpisodes(
        int podcastId, const QList<PodcastEpisode>& episodes, QString* errorMessage = nullptr
    ) -> bool;
};

#endif
