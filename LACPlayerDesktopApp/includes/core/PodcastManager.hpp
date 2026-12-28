#ifndef PODCASTMANAGER_HPP
#define PODCASTMANAGER_HPP

#include "PodcastFeedParser.hpp"

#include <QList>
#include <QSqlDatabase>
#include <QString>
#include <QNetworkAccessManager>
#include <QObject>
#include <QQmlEngine>
#include <QVariantList>
#include <QVariantMap>
#include <QtQml/qqmlregistration.h>

class PodcastManager : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

    Q_PROPERTY(QVariantList podcasts READ podcasts NOTIFY podcastsChanged)
    Q_PROPERTY(QVariantMap preview READ preview NOTIFY previewChanged)
    Q_PROPERTY(bool busy READ busy NOTIFY stateChanged)
    Q_PROPERTY(QString status READ status NOTIFY stateChanged)
    Q_PROPERTY(bool canSubscribe READ canSubscribe NOTIFY previewChanged)

    
public:

    explicit PodcastManager(QSqlDatabase& database, QObject* parent = nullptr);
    ~PodcastManager() override;
    static auto create(QQmlEngine* qmlEngine, QJSEngine* jsEngine) -> PodcastManager*;
    static void setInstance(PodcastManager* instance);

    auto podcasts() const -> QVariantList { return podcasts_; }
    auto preview() const -> QVariantMap { return preview_; }
    auto busy() const -> bool { return busy_; }
    auto status() const -> QString { return status_; }
    auto canSubscribe() const -> bool
    {
        return !pendingFeed_.feedUrl.isEmpty();
    }

    Q_INVOKABLE bool refreshPodcasts();
    Q_INVOKABLE void resetPreview();
    Q_INVOKABLE void checkFeed(const QString& url);
    Q_INVOKABLE bool subscribePreview();

    auto subscribePodcast(const PodcastFeed& feed, QString* errorMessage = nullptr) -> bool;
    auto updatePodcast(const PodcastFeed& feed, QString* errorMessage = nullptr) -> bool;
    auto unsubscribePodcast(int podcastId, QString* errorMessage = nullptr) -> bool;
    auto getPodcasts(QString* errorMessage = nullptr) -> QList<PodcastFeed>;

signals:
    void podcastsChanged();
    void previewChanged();
    void stateChanged();
    void errorOccurred(const QString& message);
    void subscriptionSucceeded();

private:

    auto saveEpisodes(
        int podcastId, const QList<PodcastEpisode>& episodes, QString* errorMessage = nullptr
    ) -> bool;
    static auto feedToVariant(const PodcastFeed& feed) -> QVariantMap;
    
    static inline PodcastManager* s_instance = nullptr;
    QSqlDatabase database_;
    QNetworkAccessManager networkManager_;
    PodcastFeedParser parser_;
    QVariantList podcasts_;
    QVariantMap preview_;
    PodcastFeed pendingFeed_;
    bool busy_ = false;
    QString status_;
};

#endif
