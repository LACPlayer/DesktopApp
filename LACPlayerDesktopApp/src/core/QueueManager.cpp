#include "core/QueueManager.hpp"

#include "core/PlayerManager.hpp"

#include <QRandomGenerator>
#include <QTimer>
#include <QUrl>
#include <QUuid>
#include <algorithm>

QueueManager::QueueManager(
    PlayerManager& player, QObject* parent
)
    : QObject(parent)
    , player_(player)
{
    connect(&player_, &PlayerManager::mediaChanged, this, &QueueManager::syncToPlayer);
    connect(&player_, &PlayerManager::stateChanged, this, &QueueManager::syncToPlayer);
    connect(&player_, &PlayerManager::playbackFinished, this, [this]() -> void {
        if (!active_ || currentTrackSession_ != player_.playbackSession())
        {
            return;
        }

        const quint64 session = currentTrackSession_;
        const quint64 generation = generation_;

        QTimer::singleShot(0, this, [this, session, generation]() -> void {
            if (active_ && generation_ == generation && currentTrackSession_ == session &&
                player_.playbackSession() == session)
            {
                finish();
            }
        });
    });
}

QueueManager::~QueueManager()
{
    if (s_instance == this)
    {
        s_instance = nullptr;
    }
}

auto QueueManager::create(
    QQmlEngine* qmlEngine, QJSEngine* jsEngine
) -> QueueManager*
{
    Q_UNUSED(jsEngine);

    Q_ASSERT(s_instance);
    Q_ASSERT(qmlEngine->thread() == s_instance->thread());

    QJSEngine::setObjectOwnership(s_instance, QJSEngine::CppOwnership);

    return s_instance;
}

void QueueManager::setInstance(
    QueueManager* instance
)
{
    s_instance = instance;
}

auto QueueManager::normalize(
    const QVariantMap& input, QVariantMap& output
) -> bool
{
    const QString type = input.value("type").toString();
    const QUrl url = input.value("source", input.value("fileUrl")).toUrl();

    if (type != "music" && type != "podcast")
    {
        emit errorOccurred("Only music and podcast are accepted.");
        return false;
    }

    const bool isHttp =
        (url.scheme() == "http" || url.scheme() == "https") && !url.host().isEmpty();

    if (!url.isValid() || url.isEmpty() || (!url.isLocalFile() && !isHttp))
    {
        emit errorOccurred("Audio source not valid.");
        return false;
    }

    output = input;
    output.insert("type", type);
    output.insert("source", url);
    return true;
}

auto QueueManager::playTrack(
    const QVariantMap& track, bool fromCollection
) -> bool
{
    if (track.isEmpty() || !player_.ready() || player_.loading())
    {
        return false;
    }

    const quint64 previousSession = player_.playbackSession();

    opening_ = true;
    player_.open(track.value("source").toUrl(), track, false);
    opening_ = false;

    if (player_.playbackSession() == previousSession)
    {
        syncToPlayer();
        return false;
    }

    ++generation_;
    currentTrack_ = player_.metadata();
    currentTrackSession_ = player_.playbackSession();
    collectionTrack_ = fromCollection;
    active_ = true;

    return true;
}

void QueueManager::syncToPlayer()
{
    if (opening_ || !active_)
    {
        return;
    }

    if (player_.playbackSession() != currentTrackSession_ || player_.videoMode() ||
        !player_.hasMedia())
    {
        ++generation_;
        active_ = false;
        collectionTrack_ = false;
        currentTrack_.clear();
        emit changed();
    }
}

void QueueManager::finish()
{
    if (!active_ || currentTrackSession_ != player_.playbackSession())
    {
        return;
    }
    if (!queueList_.isEmpty())
    {
        next();
        return;
    }
    if (repeat_ == 2 && collectionTrack_)
    {
        if (playTrack(currentTrack_, true))
        {
            emit changed();
        }
        return;
    }
    next();
}

void QueueManager::shuffleTail(
    int first
)
{
    for (int i = static_cast<int>(nextUpList_.size()) - 1; i > first; --i)
    {
        const int j = first + QRandomGenerator::global()->bounded(i - first + 1);
        nextUpList_.swapItemsAt(i, j);
    }
}

auto QueueManager::enqueue(
    const QVariantMap& media
) -> bool
{
    QVariantMap track;

    if (!normalize(media, track))
    {
        return false;
    }

    queueList_.append(track);

    emit changed();
    return true;
}

auto QueueManager::enqueueAndPlay(
    const QVariantList& media
) -> bool
{
    if (media.isEmpty() || !player_.ready() || player_.loading())
    {
        return false;
    }

    QVariantList collectionList;
    collectionList.reserve(media.size());

    for (qsizetype i = 0; i < media.size(); ++i)
    {
        QVariantMap track;

        if (!normalize(media.at(i).toMap(), track))
        {
            return false;
        }

        track.insert("queueOrder", static_cast<qlonglong>(i));
        collectionList.append(track);
    }

    const QVariantMap firstTrack = collectionList.takeFirst().toMap();

    if (!playTrack(firstTrack, true))
    {
        return false;
    }

    firstTrack_ = firstTrack;
    nextUpList_ = collectionList;
    currentTrackIndex_ = -1;

    if (shuffle_)
    {
        shuffleTail(0);
    }

    emit changed();
    return true;
}

auto QueueManager::playNow(
    const QVariantMap& media
) -> bool
{
    QVariantMap track;

    if (!normalize(media, track))
    {
        return false;
    }

    if (!playTrack(track, false))
    {
        return false;
    }

    emit changed();
    return true;
}

void QueueManager::next()
{
    if (!player_.ready() || player_.loading())
    {
        return;
    }

    if (!queueList_.isEmpty())
    {
        const QVariantMap track = queueList_.first().toMap();

        if (playTrack(track, false))
        {
            queueList_.removeFirst();
            emit changed();
        }
        return;
    }

    if (nextUpList_.isEmpty())
    {
        return;
    }

    int nextIndex = currentTrackIndex_ + 1;

    if (nextIndex >= nextUpList_.size())
    {
        if (repeat_ != 1)
        {
            return;
        }
        nextIndex = 0;
    }

    if (playTrack(nextUpList_.at(nextIndex).toMap(), true))
    {
        currentTrackIndex_ = nextIndex;
        emit changed();
    }
}

void QueueManager::previous()
{
    if (!playTrack(firstTrack_, true))
    {
        return;
    }
    currentTrackIndex_ = -1;

    emit changed();
}

void QueueManager::togglePlayback()
{
    if (!player_.ready() || player_.loading())
    {
        return;
    }

    if (!player_.hasMedia())
    {
        next();
        return;
    }
    syncToPlayer();

    const bool wasActive = active_;

    opening_ = true;
    player_.togglePlayback();
    opening_ = false;

    if (wasActive)
    {
        currentTrackSession_ = player_.playbackSession();
    }

    syncToPlayer();
    emit changed();
}

void QueueManager::clear()
{
    ++generation_;

    queueList_.clear();
    nextUpList_.clear();
    firstTrack_.clear();
    currentTrack_.clear();

    currentTrackIndex_ = -1;
    currentTrackSession_ = 0;

    active_ = false;
    collectionTrack_ = false;
    shuffle_ = false;
    repeat_ = 0;

    emit changed();
}

auto QueueManager::playQueueAt(
    int index
) -> bool
{
    if (index < 0 || index >= queueList_.size())
    {
        return false;
    }

    const QVariantMap track = queueList_.at(index).toMap();

    if (!playTrack(track, false))
    {
        return false;
    }

    queueList_.erase(queueList_.begin(), queueList_.begin() + index + 1);

    emit changed();
    return true;
}

auto QueueManager::playNextUpAt(
    int index
) -> bool
{
    if (index < 0 || index >= nextUpList_.size())
    {
        return false;
    }

    const QVariantMap track = nextUpList_.at(index).toMap();

    if (!playTrack(track, true))
    {
        return false;
    }

    currentTrackIndex_ = index;

    emit changed();
    return true;
}

void QueueManager::setShuffle(
    bool enabled
)
{
    if (shuffle_ == enabled)
    {
        return;
    }
    shuffle_ = enabled;

    const int first = currentTrackIndex_ + 1;

    if (enabled)
    {
        shuffleTail(first);
    }
    else
    {
        std::sort(
            nextUpList_.begin() + first,
            nextUpList_.end(),
            [](const QVariant& a, const QVariant& b) -> bool {
                return a.toMap().value("queueOrder").toLongLong() <
                       b.toMap().value("queueOrder").toLongLong();
            }
        );
    }

    emit changed();
}

void QueueManager::setRepeatMode(
    int mode
)
{
    if (mode < 0 || mode > 2 || repeat_ == mode)
    {
        return;
    }
    repeat_ = mode;
    emit changed();
}
