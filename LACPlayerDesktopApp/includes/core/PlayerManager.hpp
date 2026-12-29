#ifndef PLAYERMANAGER_HPP
#define PLAYERMANAGER_HPP

#include <QObject>
#include <QQmlEngine>
#include <QQueue>
#include <QSqlDatabase>
#include <QStringList>
#include <QTimer>
#include <QUrl>
#include <QVariantMap>
#include <QtQml/qqmlregistration.h>
#include <mpv/client.h>
#include <optional>

class PlayerManager : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

    Q_PROPERTY(
        bool ready READ ready NOTIFY stateChanged
    )
    Q_PROPERTY(
        bool playing READ playing NOTIFY stateChanged
    )
    Q_PROPERTY(
        bool loading READ loading NOTIFY stateChanged
    )
    Q_PROPERTY(
        bool hasMedia READ hasMedia NOTIFY mediaChanged
    )
    Q_PROPERTY(
        bool seekable READ seekable NOTIFY stateChanged
    )
    Q_PROPERTY(
        qint64 position READ position NOTIFY positionChanged
    )
    Q_PROPERTY(
        qint64 duration READ duration NOTIFY durationChanged
    )
    Q_PROPERTY(
        double volume READ volume WRITE setVolume NOTIFY volumeChanged
    )
    Q_PROPERTY(
        QString title READ title NOTIFY mediaChanged
    )
    Q_PROPERTY(
        QString artist READ artist NOTIFY mediaChanged
    )
    Q_PROPERTY(
        QUrl cover READ cover NOTIFY mediaChanged
    )
    Q_PROPERTY(
        QString lastError READ lastError NOTIFY errorChanged
    )
    Q_PROPERTY(
        QUrl source READ source NOTIFY mediaChanged
    )
    Q_PROPERTY(
        QVariantMap metadata READ metadata NOTIFY mediaChanged
    )

public:

    explicit PlayerManager(QObject* parent, const QString& audioOutput = QString());
    ~PlayerManager() override;
    static auto create(QQmlEngine* qmlEngine, QJSEngine* jsEngine) -> PlayerManager*;
    static void setInstance(PlayerManager* instance);

    auto ready() const -> bool
    {
        return mpv_ != nullptr;
    }
    auto playing() const -> bool
    {
        return loaded_ && !paused_;
    }
    auto loading() const -> bool
    {
        return loading_;
    }
    auto hasMedia() const -> bool
    {
        return !source_.isEmpty();
    }
    auto seekable() const -> bool
    {
        return loaded_ && seekable_;
    }
    auto position() const -> qint64
    {
        return position_;
    }
    auto duration() const -> qint64
    {
        return duration_;
    }
    auto volume() const -> double
    {
        return volume_;
    }
    auto title() const -> QString
    {
        return metadata_.value("title").toString();
    }
    auto artist() const -> QString
    {
        return metadata_.value("artist").toString();
    }
    auto cover() const -> QUrl
    {
        return QUrl(metadata_.value("coverImageUrl").toString());
    }
    auto lastError() const -> QString
    {
        return error_;
    }
    auto source() const -> QUrl
    {
        return source_;
    }
    auto metadata() const -> QVariantMap
    {
        return metadata_;
    }
    auto playbackSession() const -> quint64
    {
        return sessionId_;
    }
    auto videoMode() const -> bool
    {
        return videoMode_;
    }
    auto initializePersistence(const QSqlDatabase& database, QString* errorMessage = nullptr) -> bool;
    auto setUserId(int userId) -> bool;

    Q_INVOKABLE void
    open(const QUrl& source, const QVariantMap& metadata = QVariantMap(), bool videoMode = true);
    Q_INVOKABLE void play();
    Q_INVOKABLE void pause();
    Q_INVOKABLE void togglePlayback();
    Q_INVOKABLE void seek(qint64 milliseconds);
    Q_INVOKABLE void setVolume(double volume);
    Q_INVOKABLE void stop();
    Q_INVOKABLE void clear();
    Q_INVOKABLE void dismissError();
    Q_INVOKABLE void reportError(const QString& message);
    Q_INVOKABLE auto restoreSession() -> bool;
    Q_INVOKABLE void savePlaybackState();

signals:
    void stateChanged();
    void mediaChanged();
    void positionChanged();
    void durationChanged();
    void volumeChanged();
    void errorChanged();
    void errorOccurred(const QString& message);
    void playbackFinished();
    void sessionRestored();
    void persistenceError(const QString& message);

private:

    enum class Type
    {
        StopBarrier,
        Option,
        Load,
        Pause,
        Seek,
        ResumeSeek,
        Volume
    };

    struct Command
    {
        Type type;
        QStringList args;
        quint64 sessionId;
        quint64 id = 0;
    };
    void addToQueue(Type type, const QStringList& args);
    void pump();
    void pollEvents();
    void handlePropertyChange(const mpv_event_property& property);
    void handleEvent(const mpv_event& event);
    void verifyStopped();
    void resetPlayback();
    void resetPlayer(const QString& message);
    void commandError(const Command& command, int error);

    void openMedia(
        const QUrl& source,
        const QVariantMap& metadata,
        bool videoMode,
        bool resume,
        bool startPaused
    );
    auto mediaType(const QVariantMap& metadata, bool videoMode) const -> QString;
    auto mediaKey(const QUrl& source, const QVariantMap& metadata, bool videoMode) const -> QString;
    auto savedPosition(const QString& key) -> qint64;
    void saveVolumePreference();
    void reportPersistenceError(const QString& message);
    bool videoMode_ = true;

    static inline PlayerManager* s_instance = nullptr;
    mpv_handle* mpv_ = nullptr;
    QTimer timer_;
    QQueue<Command> commands_;
    std::optional<Command> currentCommand_;
    quint64 sessionId_ = 0;
    quint64 nextId_ = 100;
    quint64 stopRequestId_ = 0;
    quint64 stopSessionId_ = 0;
    bool waitingForStop_ = false;
    bool acceptingFileEvents_ = false;
    bool loaded_ = false;
    bool loading_ = false;
    bool paused_ = true;
    bool pauseRequested_ = false;
    bool seekable_ = false;
    qint64 position_ = 0;
    qint64 duration_ = 0;
    double volume_ = 0.7;
    QUrl source_;
    QVariantMap metadata_;
    QString error_;

    QSqlDatabase persistenceDb_;
    bool persistenceReady_ = false;
    int userId_ = 0;
    QTimer saveTimer_;
    QTimer volumeSaveTimer_;
    bool volumeDirty_ = false;
    bool positionValid_ = false;
    bool completed_ = false;
    bool resumeBlocked_ = false;
    std::optional<qint64> pendingResume_;
    QString persistenceError_;
};

#endif
