#ifndef QUEUEMANAGER_HPP
#define QUEUEMANAGER_HPP

#include <QObject>
#include <QQmlEngine>
#include <QVariantList>
#include <QVariantMap>
#include <QtQml/qqmlregistration.h>

class PlayerManager;

class QueueManager : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

    Q_PROPERTY(
        QVariantList queueList READ getQueueList NOTIFY changed
    )
    Q_PROPERTY(
        QVariantList nextUpList READ getNextUpList NOTIFY changed
    )
    Q_PROPERTY(
        int queueNumber READ queueNumber NOTIFY changed
    )
    Q_PROPERTY(
        int currentIndex READ currentIndex NOTIFY changed
    )
    Q_PROPERTY(
        bool active READ active NOTIFY changed
    )
    Q_PROPERTY(
        bool shuffle READ shuffle WRITE setShuffle NOTIFY changed
    )
    Q_PROPERTY(
        int repeatMode READ repeatMode WRITE setRepeatMode NOTIFY changed
    )
    Q_PROPERTY(
        bool hasCollection READ hasCollection NOTIFY changed
    )

public:

    explicit QueueManager(PlayerManager& player, QObject* parent = nullptr);
    ~QueueManager() override;
    static auto create(QQmlEngine* qmlEngine, QJSEngine* jsEngine) -> QueueManager*;
    static void setInstance(QueueManager* instance);

    auto getQueueList() const -> QVariantList
    {
        return queueList_;
    }
    auto getNextUpList() const -> QVariantList
    {
        return nextUpList_;
    }
    auto queueNumber() const -> int
    {
        return static_cast<int>(queueList_.size());
    }
    auto currentIndex() const -> int
    {
        return currentTrackIndex_;
    }
    auto active() const -> bool
    {
        return active_;
    }
    auto shuffle() const -> bool
    {
        return shuffle_;
    }
    auto repeatMode() const -> int
    {
        return repeat_;
    }
    auto hasCollection() const -> bool
    {
        return !firstTrack_.isEmpty();
    }

    Q_INVOKABLE auto enqueue(const QVariantMap& media) -> bool;
    Q_INVOKABLE auto enqueueAndPlay(const QVariantList& media) -> bool;
    Q_INVOKABLE auto playNow(const QVariantMap& media) -> bool;
    Q_INVOKABLE void next();
    Q_INVOKABLE void previous();
    Q_INVOKABLE void togglePlayback();
    Q_INVOKABLE void clear();
    Q_INVOKABLE auto playQueueAt(int index) -> bool;
    Q_INVOKABLE auto playNextUpAt(int index) -> bool;

    void setShuffle(bool enabled);
    void setRepeatMode(int mode);

signals:
    void changed();
    void errorOccurred(const QString& message);

private:

    auto normalize(const QVariantMap& input, QVariantMap& output) -> bool;
    auto playTrack(const QVariantMap& track, bool fromCollection) -> bool;
    void syncToPlayer();
    void finish();
    void shuffleTail(int first);

    static inline QueueManager* s_instance = nullptr;
    PlayerManager& player_;
    QVariantList queueList_;
    QVariantList nextUpList_;
    QVariantMap firstTrack_;
    QVariantMap currentTrack_;

    int currentTrackIndex_ = -1;
    bool collectionTrack_ = false;
    bool active_ = false;
    bool opening_ = false;
    bool shuffle_ = false;
    int repeat_ = 0;
    quint64 generation_ = 0;
    quint64 currentTrackSession_ = 0;
};

#endif
