#include "../../includes/core/PlayerManager.hpp"

#include <QByteArray>
#include <QDebug>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSqlError>
#include <QSqlQuery>
#include <QVector>
#include <QtCore/qglobal.h>
#include <cmath>
#include <limits>

namespace
{

auto mpvError(
    int code
) -> QString
{
    return QString::fromUtf8(mpv_error_string(code));
}

auto milliseconds(
    double seconds
) -> qint64
{
    if (!std::isfinite(seconds) || seconds <= 0)
    {
        return 0;
    }
    const double limit = static_cast<double>(std::numeric_limits<qint64>::max() / 1000);
    return static_cast<qint64>(qMin(seconds, limit) * 1000.0);
}

} // namespace

PlayerManager::PlayerManager(
    QObject* parent, const QString& audioOutput
)
    : QObject(parent)
{
    mpv_ = mpv_create();
    if (mpv_ == nullptr)
    {
        error_ = "Unable to create the libmpv player.";
        return;
    }
    const auto option = [this](const char* name, const char* value) -> void {
        const int result = mpv_set_option_string(mpv_, name, value);
        if (result < 0 && error_.isEmpty())
            error_ = QString("libmpv option %1: %2").arg(QString::fromUtf8(name), mpvError(result));
    };

    option("idle", "yes");
    option("vo", "libmpv");
    option("volume", "70");
    option("resume-playback", "no");
    option("save-position-on-quit", "no");

    if (!audioOutput.isEmpty())
    {
        option("ao", audioOutput.toUtf8().constData());
    }

    const int initialized = error_.isEmpty() ? mpv_initialize(mpv_) : MPV_ERROR_OPTION_ERROR;
    if (initialized < 0)
    {
        if (error_.isEmpty())
        {
            error_ = "Unable to initialize libmpv: " + mpvError(initialized);
        }
        mpv_terminate_destroy(mpv_);
        mpv_ = nullptr;
        return;
    }

    struct Property
    {
        const char* name;
        mpv_format format;
    };

    const Property properties[] = {
        {"time-pos", MPV_FORMAT_DOUBLE},
        {"duration", MPV_FORMAT_DOUBLE},
        {"pause", MPV_FORMAT_FLAG},
        {"seekable", MPV_FORMAT_FLAG}};
    quint64 id = 1;
    for (const auto& property : properties)
    {
        const int result = mpv_observe_property(mpv_, id++, property.name, property.format);
        if (result < 0)
        {
            error_ = "Unable to observe playback: " + mpvError(result);
            mpv_terminate_destroy(mpv_);
            mpv_ = nullptr;
            return;
        }
    }
    connect(&timer_, &QTimer::timeout, this, &PlayerManager::pollEvents);
    timer_.start(30);
}

PlayerManager::~PlayerManager()
{
    savePlaybackState();
    saveTimer_.stop();
    volumeSaveTimer_.stop();

    if (s_instance == this)
    {
        s_instance = nullptr;
    }

    timer_.stop();

    if (mpv_ != nullptr)
    {
        mpv_terminate_destroy(mpv_);
    }
}

auto PlayerManager::create(
    QQmlEngine* qmlEngine, QJSEngine* jsEngine
) -> PlayerManager*
{
    Q_UNUSED(qmlEngine);
    Q_UNUSED(jsEngine)

    QJSEngine::setObjectOwnership(s_instance, QJSEngine::CppOwnership);

    return s_instance;
}

void PlayerManager::setInstance(
    PlayerManager* instance
)
{
    s_instance = instance;
}

void PlayerManager::resetPlayback()
{
    loaded_ = false;
    paused_ = true;
    seekable_ = false;
    position_ = 0;
    duration_ = 0;
    positionValid_ = false;
    emit positionChanged();
    emit durationChanged();
    emit stateChanged();
}

void PlayerManager::open(
    const QUrl& source, const QVariantMap& metadata, bool videoMode
)
{
    const bool resume = videoMode || mediaType(metadata, videoMode) == "podcast";

    openMedia(source, metadata, videoMode, resume, false);
}

void PlayerManager::addToQueue(
    Type type, const QStringList& args
)
{
    if (type == Type::Seek || type == Type::Volume || type == Type::Pause)
    {
        for (qsizetype i = commands_.size(); i > 0; --i)
        {
            if (commands_[i - 1].type == type ||
                (type == Type::Seek && commands_[i - 1].type == Type::ResumeSeek))
            {
                commands_.removeAt(i - 1);
            }
        }
    }
    commands_.enqueue({type, args, sessionId_, 0});
    pump();
}

void PlayerManager::pump()
{
    if (mpv_ == nullptr || currentCommand_ || waitingForStop_ || commands_.isEmpty())
    {
        return;
    }
    Command command = commands_.dequeue();
    command.id = ++nextId_;
    currentCommand_ = command;
    if (command.type == Type::Load)
    {
        acceptingFileEvents_ = true;
    }

    QVector<QByteArray> encoded;
    for (const QString& arg : command.args)
    {
        encoded.append(arg.toUtf8());
    }
    QVector<const char*> args;
    for (const auto& arg : encoded)
    {
        args.append(arg.constData());
    }
    args.append(nullptr);
    const int result = mpv_command_async(mpv_, command.id, args.data());
    if (result < 0)
    {
        currentCommand_.reset();
        commandError(command, result);
        pump();
    }
}

void PlayerManager::commandError(
    const Command& command, int error
)
{
    if (command.sessionId != sessionId_)
    {
        return;
    }
    if (command.type == Type::ResumeSeek)
    {
        resumeBlocked_ = true;
        pendingResume_.reset();
    }
    const QString message = "Playback command resetPlayered: " + mpvError(error);
    if (command.type == Type::Load || command.type == Type::StopBarrier)
    {
        resetPlayer(message);
    }
    else
    {
        reportError(message);
    }
}

void PlayerManager::verifyStopped()
{
    if (!waitingForStop_ || stopRequestId_ || mpv_ == nullptr)
    {
        return;
    }
    stopRequestId_ = ++nextId_;
    stopSessionId_ = sessionId_;
    const int result = mpv_get_property_async(mpv_, stopRequestId_, "idle-active", MPV_FORMAT_FLAG);
    if (result < 0)
    {
        stopRequestId_ = 0;
        waitingForStop_ = false;
        resetPlayer("Unable to confirm that playback stopped: " + mpvError(result));
    }
}

void PlayerManager::pollEvents()
{
    for (int count = 0; mpv_ != nullptr && count < 256; ++count)
    {
        const mpv_event* event = mpv_wait_event(mpv_, 0);
        if (event == nullptr || event->event_id == MPV_EVENT_NONE)
        {
            break;
        }
        handleEvent(*event);
    }
    verifyStopped();
    pump();
}

void PlayerManager::handlePropertyChange(
    const mpv_event_property& property
)
{
    const QByteArray name(property.name);

    if (name == "volume")
    {
        return;
    }

    if (!acceptingFileEvents_)
    {
        return;
    }

    if (name == "time-pos" && property.format == MPV_FORMAT_DOUBLE)
    {
        if (!loaded_ || completed_)
        {
            return;
        }

        const qint64 observed = milliseconds(*static_cast<double*>(property.data));

        if (pendingResume_)
        {
            const qint64 tolerance = qMin<qint64>(250, qMax<qint64>(1, *pendingResume_ / 4));
            if (observed < *pendingResume_ - tolerance)
            {
                return;
            }
            pendingResume_.reset();
        }
        position_ = observed;
        positionValid_ = true;
        emit positionChanged();
    }
    else if (name == "duration" && property.format == MPV_FORMAT_DOUBLE)
    {
        duration_ = milliseconds(*static_cast<double*>(property.data));
        emit durationChanged();
    }
    else if (name == "pause" && property.format == MPV_FORMAT_FLAG)
    {
        paused_ = *static_cast<int*>(property.data) != 0;
        if (loaded_ && paused_)
        {
            savePlaybackState();
        }
        emit stateChanged();
    }
    else if (name == "seekable" && property.format == MPV_FORMAT_FLAG)
    {
        seekable_ = *static_cast<int*>(property.data) != 0;
        emit stateChanged();
    }
}

void PlayerManager::handleEvent(
    const mpv_event& event
)
{
    switch (event.event_id)
    {
    case MPV_EVENT_COMMAND_REPLY: {
        if (!currentCommand_ || event.reply_userdata != currentCommand_->id)
        {
            return;
        }
        const Command command = *currentCommand_;
        currentCommand_.reset();
        if (event.error < 0)
        {
            commandError(command, event.error);
        }
        else if (command.sessionId == sessionId_ && command.type == Type::StopBarrier)
        {
            waitingForStop_ = true;
        }
        break;
    }

    case MPV_EVENT_GET_PROPERTY_REPLY: {
        if (event.reply_userdata != stopRequestId_)
        {
            return;
        }
        stopRequestId_ = 0;
        if (stopSessionId_ != sessionId_ || !waitingForStop_)
        {
            return;
        }

        const auto* property = static_cast<const mpv_event_property*>(event.data);
        if (event.error < 0 || property == nullptr || property->data == nullptr || property->format != MPV_FORMAT_FLAG)
        {
            waitingForStop_ = false;
            resetPlayer("Unable to confirm that playback stopped.");
        }
        else if (*static_cast<int*>(property->data))
        {
            waitingForStop_ = false;
        }
        break;
    }

    case MPV_EVENT_FILE_LOADED: {
        if (!acceptingFileEvents_)
        {
            return;
        }
        loaded_ = true;
        loading_ = false;
        paused_ = pauseRequested_;

        int canSeek = 0;
        seekable_ =
            mpv_get_property(mpv_, "seekable", MPV_FORMAT_FLAG, &canSeek) >= 0 && canSeek != 0;

        double seconds = 0;
        if (mpv_get_property(mpv_, "duration", MPV_FORMAT_DOUBLE, &seconds) >= 0)
        {
            duration_ = milliseconds(seconds);
            emit durationChanged();
        }

        if (pendingResume_)
        {
            if (!seekable_)
            {
                resumeBlocked_ = true;
                pendingResume_.reset();
                reportPersistenceError("This stream is not seekable.");
            }
            else if (duration_ > 0 && *pendingResume_ >= duration_)
            {
                pendingResume_.reset();
            }
            else
            {
                addToQueue(
                    Type::ResumeSeek,
                    {"seek", QString::number(*pendingResume_ / 1000.0, 'f', 3), "absolute+exact"}
                );
            }
            addToQueue(Type::Pause, {"set", "pause", pauseRequested_ ? "yes" : "no"});
        }
        emit stateChanged();
        break;
    }

    case MPV_EVENT_END_FILE: {
        const auto* endFile = static_cast<const mpv_event_end_file*>(event.data);
        if (!acceptingFileEvents_ || endFile == nullptr)
        {
            return;
        }

        if (endFile->reason == MPV_END_FILE_REASON_EOF && loaded_)
        {
            completed_ = true;
            pendingResume_.reset();
            resumeBlocked_ = false;
        }
        savePlaybackState();
        acceptingFileEvents_ = false;
        loading_ = false;
        resetPlayback();

        if (endFile->reason == MPV_END_FILE_REASON_ERROR)
        {
            resetPlayer("Unable to play this media: " + mpvError(endFile->error));
        }
        else if (endFile->reason == MPV_END_FILE_REASON_EOF)
        {
            emit playbackFinished();
        }
        else if (endFile->reason == MPV_END_FILE_REASON_REDIRECT)
        {
            stop();
            reportError("Playlist files are not supported.");
        }
        break;
    }

    case MPV_EVENT_PROPERTY_CHANGE: {
        const auto* property = static_cast<const mpv_event_property*>(event.data);
        if (property != nullptr && property->data != nullptr)
        {
            handlePropertyChange(*property);
        }
        break;
    }

    case MPV_EVENT_SHUTDOWN: {
        savePlaybackState();
        timer_.stop();
        auto* engine = mpv_;
        mpv_ = nullptr;
        mpv_terminate_destroy(engine);
        resetPlayer("The playback engine has shut down. Restart LACPlayer.");
        break;
    }

    default:
        break;
    }
}

void PlayerManager::play()
{
    if (!ready() || !hasMedia())
    {
        return;
    }
    if (!loaded_ && !loading_)
    {
        open(source_, metadata_, videoMode_);
        return;
    }
    pauseRequested_ = false;
    addToQueue(Type::Pause, {"set", "pause", "no"});
}

void PlayerManager::pause()
{
    if (!ready() || (!loaded_ && !loading_))
    {
        return;
    }
    savePlaybackState();
    pauseRequested_ = true;
    addToQueue(Type::Pause, {"set", "pause", "yes"});
}

void PlayerManager::togglePlayback()
{
    if ((loaded_ || loading_) && !pauseRequested_)
    {
        pause();
    }
    else
    {
        play();
    }
}

void PlayerManager::seek(
    qint64 value
)
{
    if (!seekable())
    {
        return;
    }
    pendingResume_.reset();
    resumeBlocked_ = false;
    positionValid_ = false;
    value = qMax<qint64>(0, value);
    if (duration_ > 0)
    {
        value = qMin(value, duration_);
    }
    addToQueue(Type::Seek, {"seek", QString::number(value / 1000.0, 'f', 3), "absolute+exact"});
}

void PlayerManager::setVolume(
    double value
)
{
    if (!std::isfinite(value))
    {
        return;
    }
    volume_ = qBound(0.0, value, 1.0);
    emit volumeChanged();

    volumeDirty_ = true;

    if (persistenceReady_)
    {
        volumeSaveTimer_.start();
    }
    if (!ready())
    {
        return;
    }
    addToQueue(Type::Volume, {"set", "volume", QString::number(volume_ * 100.0, 'f', 3)});
}

void PlayerManager::stop()
{
    savePlaybackState();
    pendingResume_.reset();

    ++sessionId_;
    commands_.clear();
    acceptingFileEvents_ = false;
    waitingForStop_ = false;
    loading_ = false;
    pauseRequested_ = true;
    resetPlayback();
    if (ready())
    {
        addToQueue(Type::StopBarrier, {"stop"});
    }
}

void PlayerManager::clear()
{
    stop();
    source_ = QUrl();
    metadata_.clear();
    dismissError();
    emit mediaChanged();
}

void PlayerManager::dismissError()
{
    if (error_.isEmpty())
    {
        return;
    }
    error_.clear();
    emit errorChanged();
}

void PlayerManager::reportError(
    const QString& message
)
{
    error_ = message;
    emit errorChanged();
    emit errorOccurred(message);
}

void PlayerManager::resetPlayer(
    const QString& message
)
{
    savePlaybackState();
    commands_.clear();
    acceptingFileEvents_ = false;
    waitingForStop_ = false;
    loading_ = false;
    resetPlayback();
    reportError(message);
}

auto PlayerManager::initializePersistence(
    const QSqlDatabase& database, QString& errorMessage
) -> bool
{
    if (persistenceReady_)
    {
        return true;
    }

    if (!database.isValid() || !database.isOpen())
    {
        errorMessage = "Playback persistence requires an open database.";
        return false;
    }

    persistenceDb_ = database;

    for (const char* sql :
         {"SELECT user_id, volume, last_media_key "
          "FROM playback_preferences LIMIT 0",
          "SELECT user_id, media_key, source, metadata_json, media_type, "
          "video_mode, position_ms, duration_ms, completed, updated_at "
          "FROM playback_progress LIMIT 0",})
    {
        QSqlQuery query(persistenceDb_);
        if (!query.exec(QString::fromUtf8(sql)))
        {
            errorMessage = query.lastError().text();
            return false;
        }
    }
    saveTimer_.setInterval(5000);

    connect(&saveTimer_, &QTimer::timeout, this, &PlayerManager::savePlaybackState);
    volumeSaveTimer_.setSingleShot(true);
    volumeSaveTimer_.setInterval(400);

    connect(&volumeSaveTimer_, &QTimer::timeout, this, &PlayerManager::saveVolumePreference);
    persistenceReady_ = true;
    saveTimer_.start();

    return true;
}

auto PlayerManager::setUserId(
    int userId
) -> bool
{
    const int nextUser = qMax(0, userId);

    if (nextUser == userId_)
    {
        return true;
    }
    clear();

    volumeSaveTimer_.stop();
    userId_ = 0;
    volumeDirty_ = false;

    double restoredVolume = 0.7;

    if (nextUser > 0)
    {
        if (!persistenceReady_)
        {
            reportPersistenceError("Initialize playback persistence before selecting a profile.");
            setVolume(restoredVolume);
            return false;
        }

        QSqlQuery query(persistenceDb_);
        query.prepare(R"(
            SELECT COALESCE(preferences.volume, 0.7)
            FROM users
            LEFT JOIN playback_preferences preferences
                ON preferences.user_id = users.id
            WHERE users.id = :user
        )");

        query.bindValue(":user", nextUser);

        if (!query.exec())
        {
            reportPersistenceError(query.lastError().text());
            setVolume(restoredVolume);
            return false;
        }

        if (!query.next())
        {
            reportPersistenceError("Playback profile does not exist.");
            setVolume(restoredVolume);
            return false;
        }

        restoredVolume = query.value(0).toDouble();

        if (!std::isfinite(restoredVolume))
        {
            restoredVolume = 0.7;
        }

        userId_ = nextUser;
    }

    setVolume(restoredVolume);
    volumeDirty_ = false;
    volumeSaveTimer_.stop();

    return true;
}

auto PlayerManager::mediaType(
    const QVariantMap& metadata, bool videoMode
) const -> QString
{
    const QString type = metadata.value("type").toString();

    if (!type.isEmpty())
    {
        return type;
    }

    return videoMode ? QStringLiteral("video") : QStringLiteral("audio");
}

auto PlayerManager::mediaKey(
    const QUrl& source, const QVariantMap& metadata, bool videoMode
) const -> QString
{
    const QString type = mediaType(metadata, videoMode);
    const qlonglong id = metadata.value("id").toLongLong();

    if (id > 0 && (type == "music" || type == "movie" || type == "episode" || type == "podcast"))
    {
        return type + ":" + QString::number(id);
    }
    return QStringLiteral("url:") + source.toString(QUrl::FullyEncoded);
}

auto PlayerManager::savedPosition(
    const QString& key
) -> qint64
{
    if (!persistenceReady_ || userId_ <= 0)
    {
        return 0;
    }

    QSqlQuery query(persistenceDb_);

    query.prepare(R"(
        SELECT position_ms, completed
        FROM playback_progress
        WHERE user_id = :user
            AND media_key = :key
    )");

    query.bindValue(":user", userId_);
    query.bindValue(":key", key);

    if (!query.exec())
    {
        reportPersistenceError(query.lastError().text());
        return -1;
    }

    if (!query.next() || query.value(1).toBool())
    {
        return 0;
    }

    return qMax<qint64>(0, query.value(0).toLongLong());
}

void PlayerManager::saveVolumePreference()
{
    if (!persistenceReady_ || userId_ <= 0 || !volumeDirty_)
    {
        return;
    }

    QSqlQuery query(persistenceDb_);

    query.prepare(R"(
        INSERT INTO playback_preferences(user_id, volume)
        VALUES(:user, :volume)
        ON CONFLICT(user_id) DO UPDATE SET
            volume = excluded.volume
    )");

    query.bindValue(":user", userId_);
    query.bindValue(":volume", volume_);

    if (!query.exec())
    {
        reportPersistenceError(query.lastError().text());
        return;
    }
    volumeDirty_ = false;
}

void PlayerManager::savePlaybackState()
{
    saveVolumePreference();

    if (!persistenceReady_ || userId_ <= 0 || !hasMedia())
    {
        return;
    }

    if (completed_ && !loaded_)
    {
        return;
    }

    if (!completed_ &&
        (!loaded_ || loading_ || !positionValid_ || pendingResume_ || resumeBlocked_ || !seekable_))
    {
        return;
    }

    const QString key = mediaKey(source_, metadata_, videoMode_);
    const QString type = mediaType(metadata_, videoMode_);

    if (!persistenceDb_.transaction())
    {
        reportPersistenceError(persistenceDb_.lastError().text());
        return;
    }

    QSqlQuery query(persistenceDb_);

    query.prepare(R"(
        INSERT INTO playback_progress(
            user_id,
            media_key,
            source,
            metadata_json,
            media_type,
            video_mode,
            position_ms,
            duration_ms,
            completed
        )
        VALUES(
            :user,
            :key,
            :source,
            :metadata,
            :type,
            :video,
            :position,
            :duration,
            :completed
        )
        ON CONFLICT(user_id, media_key) DO UPDATE SET
            source = excluded.source,
            metadata_json = excluded.metadata_json,
            media_type = excluded.media_type,
            video_mode = excluded.video_mode,
            position_ms = excluded.position_ms,
            duration_ms = excluded.duration_ms,
            completed = excluded.completed,
            updated_at = CURRENT_TIMESTAMP
    )");

    query.bindValue(":user", userId_);
    query.bindValue(":key", key);
    query.bindValue(":source", source_.toString(QUrl::FullyEncoded));

    query.bindValue(
        ":metadata",
        QString::fromUtf8(
            QJsonDocument(QJsonObject::fromVariantMap(metadata_)).toJson(QJsonDocument::Compact)
        )
    );

    query.bindValue(":type", type);
    query.bindValue(":video", videoMode_ ? 1 : 0);

    query.bindValue(":position", completed_ ? qint64(0) : qMax<qint64>(0, position_));

    query.bindValue(":duration", qMax<qint64>(0, duration_));
    query.bindValue(":completed", completed_ ? 1 : 0);

    if (!query.exec())
    {
        const QString error = query.lastError().text();

        persistenceDb_.rollback();
        reportPersistenceError(error);
        return;
    }

    query.finish();
    query.prepare(R"(
        INSERT INTO playback_preferences(user_id, last_media_key)
        VALUES(:user, :key)
        ON CONFLICT(user_id) DO UPDATE SET
            last_media_key = excluded.last_media_key
    )");

    query.bindValue(":user", userId_);
    query.bindValue(":key", key);

    if (!query.exec())
    {
        const QString error = query.lastError().text();

        persistenceDb_.rollback();
        reportPersistenceError(error);
        return;
    }

    query.finish();

    if (!persistenceDb_.commit())
    {
        const QString error = persistenceDb_.lastError().text();

        persistenceDb_.rollback();
        reportPersistenceError(error);
        return;
    }
    persistenceError_.clear();
}

auto PlayerManager::restoreSession() -> bool
{
    if (!persistenceReady_ || userId_ <= 0 || !ready() || hasMedia() || loading())
    {
        return false;
    }

    QSqlQuery query(persistenceDb_);

    query.prepare(R"(
        SELECT
            progress.source,
            progress.metadata_json,
            progress.video_mode
        FROM playback_preferences preferences
        JOIN playback_progress progress
            ON progress.user_id = preferences.user_id
            AND progress.media_key = preferences.last_media_key
        WHERE preferences.user_id = :user
            AND progress.completed = 0
    )");

    query.bindValue(":user", userId_);

    if (!query.exec())
    {
        reportPersistenceError(query.lastError().text());
        return false;
    }

    if (!query.next())
    {
        return false;
    }

    const QUrl source(query.value(0).toString());
    const QJsonDocument document = QJsonDocument::fromJson(query.value(1).toByteArray());
    const bool videoMode = query.value(2).toBool();

    if (!document.isObject())
    {
        reportPersistenceError("The saved media metadata is invalid.");
        return false;
    }

    const QVariantMap metadata = document.object().toVariantMap();

    query.finish();

    const quint64 previousSession = sessionId_;

    openMedia(source, metadata, videoMode, true, true);

    const bool accepted = sessionId_ != previousSession;

    if (accepted)
    {
        emit sessionRestored();
    }
    return accepted;
}

void PlayerManager::reportPersistenceError(
    const QString& message
)
{
    if (persistenceError_ == message)
    {
        return;
    }

    persistenceError_ = message;

    qWarning().noquote() << "Playback persistence:" << message;
    emit persistenceError(message);
}

void PlayerManager::openMedia(
    const QUrl& source, const QVariantMap& metadata, bool videoMode, bool resume, bool startPaused
)
{
    if (!ready())
    {
        reportError(error_.isEmpty() ? "The player is unavailable." : error_);
        return;
    }

    QUrl resolvedSource = source;
    QVariantMap resolvedMetadata = metadata;

     if (resolvedSource.isLocalFile())
    {
        const QFileInfo file(resolvedSource.toLocalFile());
        const bool available = file.isFile() && file.isReadable();

        if (!available && mediaType(resolvedMetadata, videoMode) == "podcast")
        {
            const QUrl remoteSource = resolvedMetadata.value("audioUrl").toUrl();
            const bool validRemoteSource = remoteSource.isValid() && !remoteSource.host().isEmpty()
                && (remoteSource.scheme() == "http" || remoteSource.scheme() == "https");

            if (!validRemoteSource)
            {
                reportError("The downloaded episode is unavailable ");
                return;
            }
            resolvedSource = remoteSource;
            resolvedMetadata.insert("isDownloaded", false);
            resolvedMetadata.insert("localFilePath", QString());
        }
        else if (!available)
        {
            reportError("Media file is unavailable:\n" + resolvedSource.toLocalFile());
            return;
        }
    }

    if (!resolvedSource.isLocalFile() && (!resolvedSource.isValid()
        || resolvedSource.host().isEmpty() || (resolvedSource.scheme() != "http"
        && resolvedSource.scheme() != "https")))
    {
        reportError("Expected a local media file or an HTTP(S) URL.");
        return;
    }

    resolvedMetadata.insert("source", resolvedSource);
    savePlaybackState();

    const qint64 resumeAt = resume
        ? savedPosition(mediaKey(resolvedSource, resolvedMetadata, videoMode)) : 0;
    
    ++sessionId_;
    commands_.clear();
    acceptingFileEvents_ = false;
    waitingForStop_ = false;
    source_ = resolvedSource;
    metadata_ = resolvedMetadata;
    videoMode_ = videoMode;

    if (metadata_.value("title").toString().isEmpty())
    {
        metadata_.insert("title", source.fileName());
    }

    loading_ = true;
    completed_ = false;
    resumeBlocked_ = resumeAt < 0;
    pendingResume_ = resumeAt > 0 ? std::optional<qint64>(resumeAt) : std::nullopt;
    pauseRequested_ = startPaused;

    dismissError();
    resetPlayback();
    emit mediaChanged();

    addToQueue(Type::StopBarrier, {"stop"});
    addToQueue(Type::Option, {"set", "vid", videoMode ? "auto" : "no"});

    const QString input = resolvedSource.isLocalFile()
        ? resolvedSource.toLocalFile() : resolvedSource.toString(QUrl::FullyEncoded);

    addToQueue(Type::Volume, {"set", "volume", QString::number(volume_ * 100.0, 'f', 3)});
    addToQueue(Type::Pause, {"set", "pause", (startPaused || pendingResume_) ? "yes" : "no"});
    addToQueue(Type::Load, {"loadfile", input, "replace"});
}
