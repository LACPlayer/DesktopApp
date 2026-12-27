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
    static QueueManager* create(QQmlEngine* qmlEngine, QJSEngine* jsEngine);
    static void setInstance(QueueManager* instance);

    QVariantList getQueueList() const
    {
        return queueList_;
    }
    QVariantList getNextUpList() const
    {
        return nextUpList_;
    }
    int queueNumber() const
    {
        return static_cast<int>(queueList_.size());
    }
    int currentIndex() const
    {
        return currentTrackIndex_;
    }
    bool active() const
    {
        return active_;
    }
    bool shuffle() const
    {
        return shuffle_;
    }
    int repeatMode() const
    {
        return repeat_;
    }
    bool hasCollection() const
    {
        return !firstTrack_.isEmpty();
    }

    Q_INVOKABLE bool enqueue(const QVariantMap& media);
    Q_INVOKABLE bool enqueueAndPlay(const QVariantList& media);
    Q_INVOKABLE bool playNow(const QVariantMap& media);
    Q_INVOKABLE void next();
    Q_INVOKABLE void previous();
    Q_INVOKABLE void togglePlayback();
    Q_INVOKABLE void clear();
    Q_INVOKABLE bool playQueueAt(int index);
    Q_INVOKABLE bool playNextUpAt(int index);

    void setShuffle(bool enabled);
    void setRepeatMode(int mode);

signals:
    void changed();
    void errorOccurred(const QString& message);

private:

    bool normalize(const QVariantMap& input, QVariantMap& output);
    bool playTrack(const QVariantMap& track, bool fromCollection);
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
