#include "core/PodcastManager.hpp"

#include <QSqlError>
#include <QSqlQuery>
#include <QVariant>
#include <QFileInfo>
#include <QJSEngine>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QUrl>
#include <QRegularExpression>
#include <QTextDocumentFragment>

PodcastManager::PodcastManager(
    QSqlDatabase& database,
    QObject* parent
)
    : QObject(parent),
      database_(database)
{
}

PodcastManager::~PodcastManager()
{
    if (s_instance == this)
        s_instance = nullptr;
}

void PodcastManager::setInstance(PodcastManager* instance)
{
    s_instance = instance;
}

auto PodcastManager::create(
    QQmlEngine* qmlEngine,
    QJSEngine* jsEngine
) -> PodcastManager*
{
    Q_UNUSED(qmlEngine);
    Q_UNUSED(jsEngine);

    QJSEngine::setObjectOwnership(s_instance, QJSEngine::CppOwnership);

    return s_instance;
}

auto PodcastManager::subscribePodcast(
    const PodcastFeed& feed, QString* errorMessage
) -> bool
{
    if (!database_.transaction())
    {
        if (errorMessage)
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
        if (errorMessage)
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
        if (errorMessage)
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
        if (errorMessage)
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
        if (errorMessage)
        {
            *errorMessage = query.lastError().text();
        }
        database_.rollback();
        return false;
    }

    if (query.numRowsAffected() == 0)
    {
        if (errorMessage)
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
        if (errorMessage)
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
        if (errorMessage)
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
        if (errorMessage)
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
            if (errorMessage)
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
        if (errorMessage)
        {
            *errorMessage = query.lastError().text();
        }
        return podcasts;
    }

    while (query.next())
    {
        PodcastFeed feed;

        feed.id = query.value("id").toInt();
        feed.feedUrl = query.value("feed_url").toString();
        feed.title = query.value("title").toString();
        feed.description = query.value("description").toString();
        feed.author = query.value("author").toString();
        feed.imageUrl = query.value("image_url").toString();

        QSqlQuery episodeQuery(database_);
        episodeQuery.prepare(R"(
            SELECT id, guid, title, description, audio_url,
                image_url, publication_date, duration,
                is_downloaded, local_file_path
            FROM podcast_episodes
            WHERE podcast_id = :podcast_id
            ORDER BY publication_date ASC
        )");
        episodeQuery.bindValue(":podcast_id", feed.id);

        if (!episodeQuery.exec())
        {
            if (errorMessage)
            {
                *errorMessage = episodeQuery.lastError().text();
            }
            return {};
        }

        while (episodeQuery.next())
        {
            PodcastEpisode episode;
            episode.id = episodeQuery.value("id").toInt();
            episode.isDownloaded = episodeQuery.value("is_downloaded").toBool();
            episode.localFilePath = episodeQuery.value("local_file_path").toString();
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

auto PodcastManager::feedToVariant(const PodcastFeed& feed) -> QVariantMap
{
    QString description = feed.description;

    static const QRegularExpression acastFooter(
        QStringLiteral(
            R"(<hr\b[^>]*>\s*<p\b[^>]*>\s*(?:Hébergé par Acast|Hosted on Acast)\b)"
        ),
        QRegularExpression::CaseInsensitiveOption
    );

    const auto footerMatch = acastFooter.match(description);

    if (footerMatch.hasMatch())
        description.truncate(footerMatch.capturedStart());
    description = QTextDocumentFragment::fromHtml(description).toPlainText().trimmed();
                    
    QVariantList episodes;

    for (const PodcastEpisode& episode : feed.episodes)
    {
        QUrl source(episode.audioUrl);

        const QFileInfo localFile(episode.localFilePath);

        if (episode.isDownloaded
            && localFile.isFile()
            && localFile.isReadable())
        {
            source = QUrl::fromLocalFile(localFile.absoluteFilePath());
        }

        const bool remoteSource =
            (source.scheme() == "https" || source.scheme() == "http")
            && !source.host().isEmpty();

        const bool playable =
            source.isValid()
            && !source.isEmpty()
            && (source.isLocalFile() || remoteSource);

        episodes.append(QVariantMap {
            {"id", episode.id},
            {"podcastId", feed.id},
            {"guid", episode.guid},
            {"feedUrl", feed.feedUrl},
            {"type", "podcast"},
            {"source", source},
            {"title", episode.title},
            {"artist", feed.author},
            {"album", feed.title},
            {"description", episode.description},
            {"coverImageUrl", episode.imageUrl.isEmpty() ? feed.imageUrl : episode.imageUrl},
            {"duration", episode.duration},
            {"publicationDate", episode.publicationDate},
            {"playable", playable}
        });
    }

    return {
        {"id", feed.id},
        {"feedUrl", feed.feedUrl},
        {"title", feed.title},
        {"author", feed.author},
        {"description", description},
        {"coverImageUrl", feed.imageUrl},
        {"episodeCount", episodes.size()},
        {"episodes", episodes}
    };
}

bool PodcastManager::refreshPodcasts()
{
    QString errorMessage;
    const QList<PodcastFeed> feeds = getPodcasts(&errorMessage);

    if (!errorMessage.isEmpty())
    {
        emit errorOccurred(errorMessage);
        return false;
    }

    QVariantList result;
    result.reserve(feeds.size());

    for (const PodcastFeed& feed : feeds)
        result.append(feedToVariant(feed));

    podcasts_ = result;
    emit podcastsChanged();

    return true;
}

void PodcastManager::resetPreview()
{
    if (busy_)
        return;

    pendingFeed_ = PodcastFeed {};
    preview_.clear();
    status_.clear();

    emit previewChanged();
    emit stateChanged();
}

void PodcastManager::checkFeed(const QString& input)
{
    if (busy_)
        return;

    resetPreview();

    const QUrl url(input.trimmed());

    if (!url.isValid()
        || url.host().isEmpty()
        || (url.scheme() != "http" && url.scheme() != "https"))
    {
        status_ = "Please enter a valid HTTP or HTTPS RSS URL.";
        emit stateChanged();
        return;
    }

    busy_ = true;
    status_ = "Downloading RSS feed...";
    emit stateChanged();

    QNetworkRequest request(url);
    request.setHeader(QNetworkRequest::UserAgentHeader, "LACPlayer/1.0");
    request.setTransferTimeout(30000);

    QNetworkReply* reply = networkManager_.get(request);

    connect(reply, &QNetworkReply::finished, this, [this, reply, url]() {
        busy_ = false;

        if (reply->error() != QNetworkReply::NoError)
        {
            status_ = "Download failed: " + reply->errorString();
            reply->deleteLater();
            emit stateChanged();
            return;
        }

        const QByteArray data = reply->readAll();
        const QUrl baseUrl = reply->url();

        reply->deleteLater();

        PodcastFeed feed;
        QString errorMessage;

        if (!parser_.parse(data, feed, &errorMessage))
        {
            status_ = "Unable to read RSS feed: " + errorMessage;
            emit stateChanged();
            return;
        }

        feed.feedUrl = url.toString();

        if (!feed.imageUrl.isEmpty())
            feed.imageUrl = baseUrl.resolved(QUrl(feed.imageUrl)).toString();

        for (PodcastEpisode& episode : feed.episodes)
        {
            if (!episode.audioUrl.isEmpty())
                episode.audioUrl =
                    baseUrl.resolved(QUrl(episode.audioUrl)).toString();

            if (!episode.imageUrl.isEmpty())
                episode.imageUrl =
                    baseUrl.resolved(QUrl(episode.imageUrl)).toString();
        }

        pendingFeed_ = feed;
        preview_ = feedToVariant(feed);
        status_ = "RSS feed successfully loaded.";

        emit previewChanged();
        emit stateChanged();
    });
}

bool PodcastManager::subscribePreview()
{
    if (busy_ || !canSubscribe())
        return false;

    QString errorMessage;

    if (!subscribePodcast(pendingFeed_, &errorMessage))
    {
        status_ = "Subscription failed: " + errorMessage;
        emit stateChanged();
        return false;
    }

    resetPreview();
    refreshPodcasts();

    emit subscriptionSucceeded();
    return true;
}