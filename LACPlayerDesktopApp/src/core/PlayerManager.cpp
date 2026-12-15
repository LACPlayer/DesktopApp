#include "../../includes/core/PlayerManager.hpp"

#include <QFileInfo>
#include <QVector>
#include <cmath>
#include <limits>
#include <QByteArray>  
#include <qt6/QtCore/qglobal.h>

namespace {
QString mpvError(int code)
{
     return QString::fromUtf8(mpv_error_string(code)); 
}

qint64 milliseconds(double seconds)
{
    if (!std::isfinite(seconds) || seconds <= 0)
        return 0;
    const double limit = static_cast<double>(std::numeric_limits<qint64>::max() / 1000);
    return static_cast<qint64>(qMin(seconds, limit) * 1000.0);
}
}

PlayerManager::PlayerManager(QObject *parent, const QString &audioOutput) : QObject(parent)
{
    mpv_ = mpv_create();
    if (!mpv_) {
        error_ = "Unable to create the libmpv player.";
        return;
    }
    const auto option = [this](const char *name, const char *value) {
        const int result = mpv_set_option_string(mpv_, name, value);
        if (result < 0 && error_.isEmpty())
            error_ = QString("libmpv option %1: %2").arg(QString::fromUtf8(name), mpvError(result));
    };
    
    option("idle", "yes");
    option("vo", "libmpv");
    option("volume", "60");

    if (!audioOutput.isEmpty())
        option("ao", audioOutput.toUtf8().constData());

    const int initialized = error_.isEmpty() ? mpv_initialize(mpv_) : MPV_ERROR_OPTION_ERROR;
    if (initialized < 0) {
        if (error_.isEmpty())
            error_ = "Unable to initialize libmpv: " + mpvError(initialized);
        mpv_terminate_destroy(mpv_);
        mpv_ = nullptr;
        return;
    }

    struct Property 
    {
        const char *name; mpv_format format;
    };

    const Property properties[] = { {"time-pos", MPV_FORMAT_DOUBLE},
                                    {"duration", MPV_FORMAT_DOUBLE},
                                    {"pause", MPV_FORMAT_FLAG},
                                    {"volume", MPV_FORMAT_DOUBLE}, 
                                    {"seekable", MPV_FORMAT_FLAG}};
    quint64 id = 1;
    for (const auto &property : properties) {
        const int result = mpv_observe_property(mpv_, id++, property.name, property.format);
        if (result < 0) {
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
    timer_.stop();
    if (mpv_)
        mpv_terminate_destroy(mpv_);
}

PlayerManager *PlayerManager::create(QQmlEngine *qmlEngine, QJSEngine *jsEngine)
{
    Q_UNUSED(qmlEngine);
    Q_UNUSED(jsEngine)

    QJSEngine::setObjectOwnership(s_instance, QJSEngine::CppOwnership);
    
    return s_instance;
}


void PlayerManager::setInstance(PlayerManager *instance)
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
    emit positionChanged();
    emit durationChanged();
    emit stateChanged();
}

void PlayerManager::open(const QUrl &source, const QVariantMap &metadata, bool videoMode)
{
    if (!ready()) {
        reportError(error_.isEmpty() ? "The player is unavailable." : error_);
        return;
    }
    if (source.isLocalFile()) {
        const QFileInfo file(source.toLocalFile());
        if (!file.isFile() || !file.isReadable()) {
            reportError("This media file is unavailable or unreadable:\n" + source.toLocalFile());
            return;
        }
    } else if (!source.isValid() || source.host().isEmpty()
               || (source.scheme() != "http" && source.scheme() != "https")) {
        reportError("Expected a local media file or an HTTP(S) URL.");
        return;
    }
    ++sessionId_;
    commands_.clear();
    acceptingFileEvents_ = false;
    waitingForStop_ = false;
    source_ = source;
    metadata_ = metadata;
    videoMode_ = videoMode;
    if (metadata_.value("title").toString().isEmpty())
        metadata_.insert("title", source.fileName());
    loading_ = true;
    pauseRequested_ = false;
    dismissError();
    resetPlayback();
    emit mediaChanged();

    addToQueue(Type::StopBarrier, {"stop"});
    QString mode = videoMode ? "auto" : "no";
    addToQueue(Type::Option, {"set", "vid", mode});

    const QString input = source.isLocalFile() ? source.toLocalFile()
                                              : source.toString(QUrl::FullyEncoded);
    addToQueue(Type::Load, {"loadfile", input, "replace"});
    addToQueue(Type::Volume, {"set", "volume", QString::number(volume_ * 100.0, 'f', 3)});
    addToQueue(Type::Pause, {"set", "pause", "no"});
}

void PlayerManager::addToQueue(Type type, const QStringList &args)
{
    if (type == Type::Seek || type == Type::Volume || type == Type::Pause) {
        for (qsizetype i = commands_.size(); i > 0; --i) {
            if (commands_[i - 1].type == type)
                commands_.removeAt(i - 1);
        }
    }
    commands_.enqueue({type, args, sessionId_, 0});
    pump();
}

void PlayerManager::pump()
{
    if (!mpv_ || currentCommand_ || waitingForStop_ || commands_.isEmpty())
        return;
    Command command = commands_.dequeue();
    command.id = ++nextId_;
    currentCommand_ = command;
    if (command.type == Type::Load)
        acceptingFileEvents_ = true;

    QVector<QByteArray> encoded;
    for (const QString &arg : command.args)
        encoded.append(arg.toUtf8());
    QVector<const char *> args;
    for (const auto &arg : encoded)
        args.append(arg.constData());
    args.append(nullptr);
    const int result = mpv_command_async(mpv_, command.id, args.data());
    if (result < 0) {
        currentCommand_.reset();
        commandError(command, result);
        pump();
    }
}

void PlayerManager::commandError(const Command &command, int error)
{
    if (command.sessionId != sessionId_)
        return;
    const QString message = "Playback command resetPlayered: " + mpvError(error);
    if (command.type == Type::Load || command.type == Type::StopBarrier)
        resetPlayer(message);
    else
        reportError(message);
}

void PlayerManager::verifyStopped()
{
    if (!waitingForStop_ || stopRequestId_ || !mpv_)
        return;
    stopRequestId_ = ++nextId_;
    stopSessionId_ = sessionId_;
    const int result = mpv_get_property_async(mpv_, stopRequestId_, "idle-active", MPV_FORMAT_FLAG);
    if (result < 0) {
        stopRequestId_ = 0;
        waitingForStop_ = false;
        resetPlayer("Unable to confirm that playback stopped: " + mpvError(result));
    }
}

void PlayerManager::pollEvents()
{
    for (int count = 0; mpv_ && count < 256; ++count) {
        const mpv_event *event = mpv_wait_event(mpv_, 0);
        if (!event || event->event_id == MPV_EVENT_NONE)
            break;
        handleEvent(*event);
    }
    verifyStopped();
    pump();
}

void PlayerManager::handlePropertyChange(const mpv_event_property &property)
{
    const QByteArray name(property.name);

    if (name == "volume" && property.format == MPV_FORMAT_DOUBLE) {
        const double value = *static_cast<double *>(property.data) / 100.0;
        if (std::isfinite(value)) {
            volume_ = qBound(0.0, value, 1.0);
            emit volumeChanged();
        }
        return;
    }

    if (!acceptingFileEvents_)
        return;

    if (name == "time-pos" && property.format == MPV_FORMAT_DOUBLE) {
        position_ = milliseconds(*static_cast<double *>(property.data));
        emit positionChanged();
    } else if (name == "duration" && property.format == MPV_FORMAT_DOUBLE) {
        duration_ = milliseconds(*static_cast<double *>(property.data));
        emit durationChanged();
    } else if (name == "pause" && property.format == MPV_FORMAT_FLAG) {
        paused_ = *static_cast<int *>(property.data) != 0;
        emit stateChanged();
    } else if (name == "seekable" && property.format == MPV_FORMAT_FLAG) {
        seekable_ = *static_cast<int *>(property.data) != 0;
        emit stateChanged();
    }
}

void PlayerManager::handleEvent(const mpv_event &event)
{
    switch (event.event_id) {
        case MPV_EVENT_COMMAND_REPLY: {
            if (!currentCommand_ || event.reply_userdata != currentCommand_->id)
                return;
            const Command command = *currentCommand_;
            currentCommand_.reset();
            if (event.error < 0)
                commandError(command, event.error);
            else if (command.sessionId == sessionId_ && command.type == Type::StopBarrier)
                waitingForStop_ = true;
            break;
        }

        case MPV_EVENT_GET_PROPERTY_REPLY: {
            if (event.reply_userdata != stopRequestId_)
                return;
            stopRequestId_ = 0;
            if (stopSessionId_ != sessionId_ || !waitingForStop_)
                return;

            const auto *property = static_cast<const mpv_event_property *>(event.data);
            if (event.error < 0 || !property || !property->data || property->format != MPV_FORMAT_FLAG) {
                waitingForStop_ = false;
                resetPlayer("Unable to confirm that playback stopped.");
            } else if (*static_cast<int *>(property->data)) {
                waitingForStop_ = false;
            }
            break;
        }

        case MPV_EVENT_FILE_LOADED: {
            if (!acceptingFileEvents_)
                return;
            loaded_ = true;
            loading_ = false;
            paused_ = pauseRequested_;
            emit stateChanged();
            break;
        }

        case MPV_EVENT_END_FILE: {
            const auto *endFile = static_cast<const mpv_event_end_file *>(event.data);
            if (!acceptingFileEvents_ || !endFile)
                return;

            acceptingFileEvents_ = false;
            resetPlayback();
            if (endFile->reason == MPV_END_FILE_REASON_ERROR)
                resetPlayer("Unable to play this media: " + mpvError(endFile->error));
            else if (endFile->reason == MPV_END_FILE_REASON_EOF)
                emit playbackFinished();
            else if (endFile->reason == MPV_END_FILE_REASON_REDIRECT) {
                stop();
                reportError("Playlist files are not supported.");
            }
            break;
        }

        case MPV_EVENT_PROPERTY_CHANGE: {
            const auto *property = static_cast<const mpv_event_property *>(event.data);
            if (property && property->data)
                handlePropertyChange(*property);
            break;
        }

        case MPV_EVENT_SHUTDOWN: {
            timer_.stop();
            auto *engine = mpv_;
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
        return;
    if (!loaded_ && !loading_) {
        open(source_, metadata_, videoMode_);
        return;
    }
    pauseRequested_ = false;
    addToQueue(Type::Pause, {"set", "pause", "no"});
}

void PlayerManager::pause()
{
    if (!ready() || (!loaded_ && !loading_))
        return;
    pauseRequested_ = true;
    addToQueue(Type::Pause, {"set", "pause", "yes"});
}

void PlayerManager::togglePlayback()
{
    if ((loaded_ || loading_) && !pauseRequested_)
        pause();
    else
        play();
}

void PlayerManager::seek(qint64 value)
{
    if (!seekable())
        return;
    value = qMax<qint64>(0, value);
    if (duration_ > 0)
        value = qMin(value, duration_);
    addToQueue(Type::Seek, {"seek", QString::number(value / 1000.0, 'f', 3), "absolute+exact"});
}

void PlayerManager::setVolume(double value)
{
    if (!ready() || !std::isfinite(value))
        return;
    volume_ = qBound(0.0, value, 1.0);
    emit volumeChanged();
    addToQueue(Type::Volume, {"set", "volume", QString::number(volume_ * 100.0, 'f', 3)});
}

void PlayerManager::stop()
{
    ++sessionId_;
    commands_.clear();
    acceptingFileEvents_ = false;
    waitingForStop_ = false;
    loading_ = false;
    pauseRequested_ = true;
    resetPlayback();
    if (ready())
        addToQueue(Type::StopBarrier, {"stop"});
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
        return;
    error_.clear();
    emit errorChanged();
}

void PlayerManager::reportError(const QString &message)
{
    error_ = message;
    emit errorChanged();
    emit errorOccurred(message);
}

void PlayerManager::resetPlayer(const QString &message)
{
    commands_.clear();
    acceptingFileEvents_ = false;
    waitingForStop_ = false;
    loading_ = false;
    resetPlayback();
    reportError(message);
}
