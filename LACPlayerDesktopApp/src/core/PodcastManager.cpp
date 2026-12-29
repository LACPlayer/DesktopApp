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
#include <QDir>
#include <QFile>
#include <QStandardPaths>
#include <QStringList>
#include <QTimer>
#include <QUuid>
#include <algorithm>
#include <utility>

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
    if (downloadReply_)
    {
        disconnect(downloadReply_, nullptr, this, nullptr);
        downloadReply_->abort();
    }
    if (downloadFile_)
    {
        downloadFile_->cancelWriting();
    }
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
        QStringLiteral(R"(<hr\b[^>]*>\s*<p\b[^>]*>\s*(?:Hébergé par Acast|Hosted on Acast)\b)"),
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
        const bool downloaded = 
            episode.isDownloaded && localFile.isFile()
            && localFile.isReadable() && localFile.size() > 0;

        if (downloaded)
            source = QUrl::fromLocalFile(localFile.absoluteFilePath());

        const bool remoteSource =
            (source.scheme() == "https" || source.scheme() == "http")
            && !source.host().isEmpty();

        const bool playable =
            source.isValid() && !source.isEmpty()
            && (source.isLocalFile() || remoteSource);

        const QUrl remoteUrl(episode.audioUrl);
        const bool downloadable =
            remoteUrl.isValid() && !remoteUrl.host().isEmpty()
            && (remoteUrl.scheme() == "http" || remoteUrl.scheme() == "https");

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
            {"playable", playable},
            {"audioUrl", episode.audioUrl},
            {"isDownloaded", downloaded},
            {"localFilePath", downloaded ? localFile.absoluteFilePath() : QString()},
            {"downloadable", downloadable}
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

    QVariantList downloaded;

    for (const QVariant& value : result)
    {
        const QVariantList episodes = value.toMap().value("episodes").toList();
        for (const QVariant& episode : episodes)
        {
            if (episode.toMap().value("isDownloaded").toBool())
                downloaded.append(episode);
        }
    }

    podcasts_ = result;
    downloadedEpisodes_ = downloaded;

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

    if (!url.isValid() || url.host().isEmpty()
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

    connect(reply, &QNetworkReply::finished, this,
        [this, reply, url]() {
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
                    episode.audioUrl = baseUrl.resolved(QUrl(episode.audioUrl)).toString();

                if (!episode.imageUrl.isEmpty())
                    episode.imageUrl = baseUrl.resolved(QUrl(episode.imageUrl)).toString();
            }

            pendingFeed_ = feed;
            preview_ = feedToVariant(feed);
            status_ = "RSS feed successfully loaded.";

            emit previewChanged();
            emit stateChanged();
        }
    );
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

bool PodcastManager::downloadEpisode(int episodeId)
{
    if (scheduledDownloads_.contains(episodeId))
        return true;

    QSqlQuery query(database_);
    query.prepare(
        "SELECT audio_url, is_downloaded, local_file_path "
        "FROM podcast_episodes WHERE id = :id"
    );
    query.bindValue(":id", episodeId);

    if (!query.exec())
    {
        setDownloadState(episodeId, "error", -1, query.lastError().text());
        return false;
    }

    if (!query.next())
    {
        setDownloadState(episodeId, "error", -1, "Episode not found.");
        return false;
    }

    const QFileInfo file(query.value("local_file_path").toString());

    if (query.value("is_downloaded").toBool()
        && file.isFile() && file.isReadable() && file.size() > 0)
    {
        setDownloadState(episodeId, "downloaded", 100);
        return true;
    }

    const QUrl url(query.value("audio_url").toString());

    if (!url.isValid() || url.host().isEmpty()
        || (url.scheme() != "http" && url.scheme() != "https"))
    {
        setDownloadState(episodeId, "error", -1, "Invalid episode audio URL.");
        return false;
    }

    downloadQueue_.enqueue(episodeId);
    scheduledDownloads_.insert(episodeId);

    setDownloadState(episodeId, "queued");

    QTimer::singleShot(0, this, &PodcastManager::startNextDownload);
    return true;
}

int PodcastManager::downloadPodcast(int podcastId)
{
    QSqlQuery query(database_);
    query.prepare(
        "SELECT id FROM podcast_episodes "
        "WHERE podcast_id = :id ORDER BY id"
    );
    query.bindValue(":id", podcastId);

    if (!query.exec())
    {
        emit errorOccurred(query.lastError().text());
        return 0;
    }

    QList<int> ids;

    while (query.next())
    {
        ids.append(query.value(0).toInt());
    }

    query.finish();

    int added = 0;

    for (const int id : ids)
    {
        const bool alreadyScheduled = scheduledDownloads_.contains(id);
        if (downloadEpisode(id) && !alreadyScheduled && scheduledDownloads_.contains(id))
            ++added;
    }

    return added;
}

void PodcastManager::cancelDownloads()
{
    while (!downloadQueue_.isEmpty())
    {
        const int id = downloadQueue_.dequeue();

        scheduledDownloads_.remove(id);
        setDownloadState(id, "idle");
    }

    if (downloadReply_)
    {
        downloadCancelled_ = true;
        downloadReply_->abort();
    }
}

auto PodcastManager::episodeForId(
    int episodeId
) const -> QVariantMap
{
    for (const QVariant& value : podcasts_)
    {
        const QVariantList episodes =
            value.toMap().value("episodes").toList();

        for (const QVariant& episode : episodes)
        {
            QVariantMap media = episode.toMap();

            if (media.value("id").toInt() != episodeId)
            {
                continue;
            }

            const QFileInfo file(
                media.value("localFilePath").toString()
            );

            const bool local =
                media.value("isDownloaded").toBool()
                && file.isFile()
                && file.isReadable()
                && file.size() > 0;

            const QUrl source =
                local
                    ? QUrl::fromLocalFile(file.absoluteFilePath())
                    : QUrl(media.value("audioUrl").toString());

            media.insert("isDownloaded", local);
            media.insert("source", source);

            media.insert(
                "playable",
                source.isValid()
                    && !source.isEmpty()
                    && (
                        source.isLocalFile()
                        || (
                            !source.host().isEmpty()
                            && (
                                source.scheme() == "http"
                                || source.scheme() == "https"
                            )
                        )
                    )
            );

            return media;
        }
    }

    return {};
}

void PodcastManager::setDownloadState(
    int episodeId,
    const QString& state,
    int progress,
    const QString& error
)
{
    const QString key = QString::number(episodeId);

    const QVariantMap value {
        {"state", state},
        {"progress", progress},
        {"error", error}
    };

    if (downloadStates_.value(key).toMap() == value)
    {
        return;
    }

    downloadStates_.insert(key, value);
    emit downloadsChanged();
}




void PodcastManager::startNextDownload()
{
    if (downloadingId_ >= 0)
    {
        return;
    }

    while (!downloadQueue_.isEmpty())
    {
        const int id = downloadQueue_.dequeue();

        QSqlQuery query(database_);
        query.prepare(
            "SELECT audio_url, is_downloaded, local_file_path "
            "FROM podcast_episodes WHERE id = :id"
        );
        query.bindValue(":id", id);

        const bool queryOk = query.exec();

        if (!queryOk || !query.next())
        {
            scheduledDownloads_.remove(id);

            setDownloadState(
                id,
                "error",
                -1,
                queryOk
                    ? "Episode no longer exists."
                    : query.lastError().text()
            );

            continue;
        }

        const QFileInfo existing(
            query.value("local_file_path").toString()
        );

        if (query.value("is_downloaded").toBool()
            && existing.isFile()
            && existing.isReadable()
            && existing.size() > 0)
        {
            scheduledDownloads_.remove(id);
            setDownloadState(id, "downloaded", 100);
            continue;
        }

        const QString audioUrl =
            query.value("audio_url").toString();

        const QUrl url(audioUrl);

        if (!url.isValid()
            || url.host().isEmpty()
            || (url.scheme() != "http" && url.scheme() != "https"))
        {
            scheduledDownloads_.remove(id);

            setDownloadState(
                id,
                "error",
                -1,
                "Invalid episode audio URL."
            );

            continue;
        }

        const QString dataRoot =
            QStandardPaths::writableLocation(
                QStandardPaths::AppDataLocation
            );

        const QString directory =
            dataRoot + "/podcasts/downloads";

        if (dataRoot.isEmpty() || !QDir().mkpath(directory))
        {
            scheduledDownloads_.remove(id);

            setDownloadState(
                id,
                "error",
                -1,
                "Cannot create the download directory."
            );

            continue;
        }

        QString suffix =
            QFileInfo(url.path()).suffix().toLower();

        const QStringList extensions {
            "mp3",
            "m4a",
            "mp4",
            "aac",
            "ogg",
            "opus",
            "flac",
            "wav"
        };

        if (!extensions.contains(suffix))
        {
            suffix = "audio";
        }

        const QString path = QDir(directory).filePath(
            QString("episode-%1-%2.%3")
                .arg(id)
                .arg(
                    QUuid::createUuid().toString(
                        QUuid::WithoutBraces
                    ),
                    suffix
                )
        );

        auto output = std::make_unique<QSaveFile>(path);
        output->setDirectWriteFallback(false);

        if (!output->open(QIODevice::WriteOnly))
        {
            scheduledDownloads_.remove(id);

            setDownloadState(
                id,
                "error",
                -1,
                output->errorString()
            );

            continue;
        }

        downloadingId_ = id;
        downloadingUrl_ = audioUrl;
        downloadPath_ = path;
        downloadFile_ = std::move(output);

        downloadError_.clear();
        downloadCancelled_ = false;
        downloadedBytes_ = 0;

        QNetworkRequest request(url);

        request.setHeader(
            QNetworkRequest::UserAgentHeader,
            "LACPlayer/1.0"
        );

        request.setRawHeader("Accept-Encoding", "identity");

        request.setAttribute(
            QNetworkRequest::RedirectPolicyAttribute,
            QNetworkRequest::NoLessSafeRedirectPolicy
        );

        request.setTransferTimeout(30000);

        downloadReply_ = networkManager_.get(request);
        downloadReply_->setReadBufferSize(256 * 1024);

        connect(
            downloadReply_,
            &QIODevice::readyRead,
            this,
            &PodcastManager::writeDownloadChunk
        );

        connect(
            downloadReply_,
            &QNetworkReply::downloadProgress,
            this,
            [this](qint64 received, qint64 total) {
                const int progress = total > 0
                    ? static_cast<int>(
                        std::clamp(
                            100.0 * received / total,
                            0.0,
                            99.0
                        )
                    )
                    : -1;

                setDownloadState(
                    downloadingId_,
                    "downloading",
                    progress
                );
            }
        );

        connect(
            downloadReply_,
            &QNetworkReply::finished,
            this,
            &PodcastManager::finishDownload
        );

        setDownloadState(id, "downloading");
        return;
    }
}

void PodcastManager::writeDownloadChunk()
{
    if (!downloadReply_
        || !downloadFile_
        || !downloadError_.isEmpty()
        || downloadCancelled_)
    {
        return;
    }

    const int statusCode =
        downloadReply_->attribute(
            QNetworkRequest::HttpStatusCodeAttribute
        ).toInt();

    if (statusCode != 200)
    {
        return;
    }

    while (downloadReply_->bytesAvailable() > 0)
    {
        const QByteArray bytes =
            downloadReply_->read(64 * 1024);

        if (bytes.isEmpty())
        {
            break;
        }

        if (downloadFile_->write(bytes) != bytes.size())
        {
            downloadError_ =
                "Cannot write episode: "
                + downloadFile_->errorString();

            downloadReply_->abort();
            return;
        }

        downloadedBytes_ += bytes.size();
    }
}

void PodcastManager::finishDownload()
{
    QNetworkReply* reply = downloadReply_.data();

    if (!reply || !downloadFile_)
    {
        return;
    }

    // Avoid re-entering this slot if draining the final bytes
    // encounters a disk error and aborts the reply.
    disconnect(
        reply,
        &QNetworkReply::finished,
        this,
        &PodcastManager::finishDownload
    );

    writeDownloadChunk();

    QString error = downloadError_;
    const bool cancelled = downloadCancelled_;
    const int id = downloadingId_;

    if (!cancelled && error.isEmpty())
    {
        const int code =
            reply->attribute(
                QNetworkRequest::HttpStatusCodeAttribute
            ).toInt();

        const QString mime =
            reply->header(QNetworkRequest::ContentTypeHeader)
                .toString()
                .section(';', 0, 0)
                .trimmed()
                .toLower();

        if (reply->error() != QNetworkReply::NoError)
        {
            error = reply->errorString();
        }
        else if (code != 200)
        {
            error = QString("Unexpected HTTP status: %1").arg(code);
        }
        else if (downloadedBytes_ <= 0)
        {
            error = "The downloaded episode is empty.";
        }
        else if (mime.startsWith("text/")
                 || mime.contains("json")
                 || mime.contains("xml"))
        {
            error = "The server returned a document instead of an audio file.";
        }
        else
        {
            bool hasLength = false;

            const qint64 length =
                reply->header(QNetworkRequest::ContentLengthHeader)
                    .toLongLong(&hasLength);

            const QByteArray encoding =
                reply->rawHeader("Content-Encoding")
                    .trimmed()
                    .toLower();

            if (hasLength
                && (encoding.isEmpty() || encoding == "identity")
                && length != downloadedBytes_)
            {
                error = "The episode download is incomplete.";
            }
        }
    }

    if (cancelled || !error.isEmpty())
    {
        downloadFile_->cancelWriting();
    }
    else if (!downloadFile_->commit())
    {
        error = "Cannot save episode: " + downloadFile_->errorString();
    }
    else
    {
        QSqlQuery update(database_);
        update.prepare(
            "UPDATE podcast_episodes "
            "SET is_downloaded = 1, local_file_path = :path "
            "WHERE id = :id AND audio_url = :url"
        );

        update.bindValue(":path", downloadPath_);
        update.bindValue(":id", id);
        update.bindValue(":url", downloadingUrl_);

        if (!update.exec())
        {
            error = update.lastError().text();
        }
        else if (update.numRowsAffected() != 1)
        {
            error =
                "Episode removed or updated during download. "
                "Please retry.";
        }

        if (!error.isEmpty())
        {
            QFile::remove(downloadPath_);
        }
    }

    disconnect(reply, nullptr, this, nullptr);
    reply->deleteLater();

    downloadReply_.clear();
    downloadFile_.reset();
    downloadingId_ = -1;

    scheduledDownloads_.remove(id);

    if (cancelled)
    {
        setDownloadState(id, "idle");
    }
    else if (!error.isEmpty())
    {
        setDownloadState(id, "error", -1, error);
    }
    else
    {
        refreshPodcasts();
        setDownloadState(id, "downloaded", 100);
    }

    QTimer::singleShot(
        0,
        this,
        &PodcastManager::startNextDownload
    );
}

