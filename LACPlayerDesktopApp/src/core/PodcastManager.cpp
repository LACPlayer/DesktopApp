#include "../../includes/core/PodcastManager.hpp"

#include <QSqlError>
#include <QSqlQuery>
#include <QVariant>

PodcastManager::PodcastManager(
    QSqlDatabase& database
)
    : database_(database)
{
}

auto PodcastManager::subscribePodcast(
    const PodcastFeed& feed, QString* errorMessage
) -> bool
{
    if (!database_.transaction())
    {
        if (errorMessage != nullptr)
        {
            *errorMessage = database_.lastError().text();
        }
        return false;
    }

    QSqlQuery query(database_);
    query.prepare(R"(
        INSERT INTO podcasts (
            feed_url,
            title,
            description,
            author,
            image_url
        )
        VALUES (
            :feed_url,
            :title,
            :description,
            :author,
            :image_url
        )
    )");

    query.bindValue(":feed_url", feed.feedUrl);
    query.bindValue(":title", feed.title);
    query.bindValue(":description", feed.description);
    query.bindValue(":author", feed.author);
    query.bindValue(":image_url", feed.imageUrl);

    if (!query.exec())
    {
        if (errorMessage != nullptr)
        {
            *errorMessage = query.lastError().text();
        }
        database_.rollback();
        return false;
    }

    const int podcastId = query.lastInsertId().toInt();

    if (!saveEpisodes(podcastId, feed.episodes, errorMessage))
    {
        database_.rollback();
        return false;
    }

    if (!database_.commit())
    {
        if (errorMessage != nullptr)
        {
            *errorMessage = database_.lastError().text();
        }
        database_.rollback();
        return false;
    }
    return true;
}

auto PodcastManager::updatePodcast(
    const PodcastFeed& feed, QString* errorMessage
) -> bool
{
    if (!database_.transaction())
    {
        if (errorMessage != nullptr)
        {
            *errorMessage = database_.lastError().text();
        }
        return false;
    }

    QSqlQuery query(database_);
    query.prepare(R"(
        UPDATE podcasts
        SET title = :title,
            description = :description,
            author = :author,
            image_url = :image_url,
            last_checked = CURRENT_TIMESTAMP
        WHERE feed_url = :feed_url
    )");

    query.bindValue(":title", feed.title);
    query.bindValue(":description", feed.description);
    query.bindValue(":author", feed.author);
    query.bindValue(":image_url", feed.imageUrl);
    query.bindValue(":feed_url", feed.feedUrl);

    if (!query.exec())
    {
        if (errorMessage != nullptr)
        {
            *errorMessage = query.lastError().text();
        }
        database_.rollback();
        return false;
    }

    if (query.numRowsAffected() == 0)
    {
        if (errorMessage != nullptr)
        {
            *errorMessage = "Podcast not found.";
        }
        database_.rollback();
        return false;
    }

    QSqlQuery idQuery(database_);
    idQuery.prepare("SELECT id FROM podcasts WHERE feed_url = :feed_url");
    idQuery.bindValue(":feed_url", feed.feedUrl);

    if (!idQuery.exec() || !idQuery.next())
    {
        if (errorMessage != nullptr)
        {
            *errorMessage = idQuery.lastError().text();
        }
        database_.rollback();
        return false;
    }

    const int podcastId = idQuery.value(0).toInt();

    if (!saveEpisodes(podcastId, feed.episodes, errorMessage))
    {
        database_.rollback();
        return false;
    }

    if (!database_.commit())
    {
        if (errorMessage != nullptr)
        {
            *errorMessage = database_.lastError().text();
        }
        database_.rollback();
        return false;
    }
    return true;
}

auto PodcastManager::unsubscribePodcast(
    int podcastId, QString* errorMessage
) -> bool
{
    QSqlQuery query(database_);

    query.prepare("DELETE FROM podcasts WHERE id = :id");
    query.bindValue(":id", podcastId);

    if (!query.exec())
    {
        if (errorMessage != nullptr)
        {
            *errorMessage = query.lastError().text();
        }
        return false;
    }
    return true;
}

auto PodcastManager::saveEpisodes(
    int podcastId, const QList<PodcastEpisode>& episodes, QString* errorMessage
) -> bool
{
    QSqlQuery query(database_);
    query.prepare(R"(
        INSERT INTO podcast_episodes (
            podcast_id,
            guid,
            title,
            description,
            audio_url,
            image_url,
            publication_date,
            duration
        )
        VALUES (
            :podcast_id,
            :guid,
            :title,
            :description,
            :audio_url,
            :image_url,
            :publication_date,
            :duration
        )
        ON CONFLICT(podcast_id, guid) DO UPDATE SET
            title = excluded.title,
            description = excluded.description,
            audio_url = excluded.audio_url,
            image_url = excluded.image_url,
            publication_date = excluded.publication_date,
            duration = excluded.duration
    )");

    for (const PodcastEpisode& episode : episodes)
    {
        query.bindValue(":podcast_id", podcastId);
        query.bindValue(":guid", episode.guid);
        query.bindValue(":title", episode.title);
        query.bindValue(":description", episode.description);
        query.bindValue(":audio_url", episode.audioUrl);
        query.bindValue(":image_url", episode.imageUrl);
        query.bindValue(":publication_date", episode.publicationDate);
        query.bindValue(":duration", episode.duration);

        if (!query.exec())
        {
            if (errorMessage != nullptr)
            {
                *errorMessage = query.lastError().text();
            }
            return false;
        }
    }
    return true;
}

auto PodcastManager::getPodcasts(
    QString* errorMessage
) -> QList<PodcastFeed>
{
    QList<PodcastFeed> podcasts;

    QSqlQuery query(database_);
    if (!query.exec(R"(
        SELECT id, feed_url, title, description, author, image_url
        FROM podcasts
        ORDER BY date_subscribed DESC
    )"))
    {
        if (errorMessage != nullptr)
        {
            *errorMessage = query.lastError().text();
        }
        return podcasts;
    }

    while (query.next())
    {
        PodcastFeed feed;
        const int podcastId = query.value("id").toInt();

        feed.feedUrl = query.value("feed_url").toString();
        feed.title = query.value("title").toString();
        feed.description = query.value("description").toString();
        feed.author = query.value("author").toString();
        feed.imageUrl = query.value("image_url").toString();

        QSqlQuery episodeQuery(database_);
        episodeQuery.prepare(R"(
            SELECT guid, title, description, audio_url,
                   image_url, publication_date, duration
            FROM podcast_episodes
            WHERE podcast_id = :podcast_id
            ORDER BY publication_date DESC
        )");
        episodeQuery.bindValue(":podcast_id", podcastId);

        if (!episodeQuery.exec())
        {
            if (errorMessage != nullptr)
            {
                *errorMessage = episodeQuery.lastError().text();
            }
            return {};
        }

        while (episodeQuery.next())
        {
            PodcastEpisode episode;
            episode.guid = episodeQuery.value("guid").toString();
            episode.title = episodeQuery.value("title").toString();
            episode.description = episodeQuery.value("description").toString();
            episode.audioUrl = episodeQuery.value("audio_url").toString();
            episode.imageUrl = episodeQuery.value("image_url").toString();
            episode.publicationDate = episodeQuery.value("publication_date").toString();
            episode.duration = episodeQuery.value("duration").toString();

            feed.episodes.append(episode);
        }
        podcasts.append(feed);
    }
    return podcasts;
}
