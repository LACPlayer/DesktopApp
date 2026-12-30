#ifndef PODCASTMANAGER_HPP
#define PODCASTMANAGER_HPP

#include "PodcastFeedParser.hpp"

#include <QList>
#include <QNetworkAccessManager>
#include <QObject>
#include <QPointer>
#include <QQmlEngine>
#include <QQueue>
#include <QSaveFile>
#include <QSet>
#include <QSqlDatabase>
#include <QString>
#include <QVariantList>
#include <QVariantMap>
#include <QtQml/qqmlregistration.h>
#include <memory>

class PodcastManager : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

    Q_PROPERTY(
        QVariantList podcasts READ podcasts NOTIFY podcastsChanged
    )
    Q_PROPERTY(
        QVariantMap preview READ preview NOTIFY previewChanged
    )
    Q_PROPERTY(
        bool busy READ busy NOTIFY stateChanged
    )
    Q_PROPERTY(
        QString status READ status NOTIFY stateChanged
    )
    Q_PROPERTY(
        bool canSubscribe READ canSubscribe NOTIFY previewChanged
    )
    Q_PROPERTY(
        QVariantList downloadedEpisodes READ downloadedEpisodes NOTIFY podcastsChanged
    )
    Q_PROPERTY(
        QVariantMap downloadStates READ downloadStates NOTIFY downloadsChanged
    )
    Q_PROPERTY(
        int pendingDownloads READ pendingDownloads NOTIFY downloadsChanged
    )

public:

    explicit PodcastManager(QSqlDatabase& database, QObject* parent = nullptr);
    ~PodcastManager() override;
    static auto create(QQmlEngine* qmlEngine, QJSEngine* jsEngine) -> PodcastManager*;
    static void setInstance(PodcastManager* instance);

    auto podcasts() const -> QVariantList
    {
        return podcasts_;
    }
    auto preview() const -> QVariantMap
    {
        return preview_;
    }
    auto busy() const -> bool
    {
        return busy_;
    }
    auto status() const -> QString
    {
        return status_;
    }
    auto canSubscribe() const -> bool
    {
        return !pendingFeed_.feedUrl.isEmpty();
    }
    auto downloadedEpisodes() const -> QVariantList
    {
        return downloadedEpisodes_;
    }
    auto downloadStates() const -> QVariantMap
    {
        return downloadStates_;
    }
    auto pendingDownloads() const -> int
    {
        return static_cast<int>(scheduledDownloads_.size());
    }

    Q_INVOKABLE bool refreshPodcasts();
    Q_INVOKABLE void resetPreview();
    Q_INVOKABLE void checkFeed(const QString& url);
    Q_INVOKABLE bool subscribePreview();
    Q_INVOKABLE bool downloadEpisode(int episodeId);
    Q_INVOKABLE int downloadPodcast(int podcastId);
    Q_INVOKABLE void cancelDownloads();
    Q_INVOKABLE QVariantMap episodeForId(int episodeId) const;
    Q_INVOKABLE bool removeDownload(int episodeId);
    Q_INVOKABLE bool unsubscribe(int podcastId);

    auto subscribePodcast(const PodcastFeed& feed, QString& errorMessage) -> bool;
    auto updatePodcast(const PodcastFeed& feed, QString& errorMessage) -> bool;
    auto unsubscribePodcast(int podcastId, QString& errorMessage) -> bool;
    auto getPodcasts(QString& errorMessage) -> QList<PodcastFeed>;

signals:
    void podcastsChanged();
    void previewChanged();
    void stateChanged();
    void downloadsChanged();
    void errorOccurred(const QString& message);
    void subscriptionSucceeded();

private:

    auto saveEpisodes(int podcastId, const QList<PodcastEpisode>& episodes, QString& errorMessage)
        -> bool;
    static auto feedToVariant(const PodcastFeed& feed) -> QVariantMap;

    void startNextDownload();
    void writeDownloadChunk();
    void finishDownload();
    void setDownloadState(
        int episodeId, const QString& state, int progress = -1, const QString& error = QString()
    );

    static inline PodcastManager* s_instance = nullptr;
    QSqlDatabase database_;
    QNetworkAccessManager networkManager_;
    PodcastFeedParser parser_;
    QVariantList podcasts_;
    QVariantList downloadedEpisodes_;
    QVariantMap preview_;
    PodcastFeed pendingFeed_;
    bool busy_ = false;
    QString status_;

    QVariantMap downloadStates_;
    QQueue<int> downloadQueue_;
    QSet<int> scheduledDownloads_;

    QPointer<QNetworkReply> downloadReply_;
    std::unique_ptr<QSaveFile> downloadFile_;
    int downloadingId_ = -1;
    QString downloadingUrl_;
    QString downloadPath_;
    QString downloadError_;
    qint64 downloadedBytes_ = 0;
    bool downloadCancelled_ = false;
};

#endif
