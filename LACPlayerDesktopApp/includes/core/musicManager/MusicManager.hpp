#ifndef MUSICMANAGER_HPP
#define MUSICMANAGER_HPP

#include "MusicStruct.hpp"

#include <QByteArray>
#include <QFutureWatcher>
#include <QList>
#include <QObject>
#include <QQmlEngine>
#include <QSqlDatabase>
#include <QUrl>
#include <QVariantList>
#include <QtQml/qqmlregistration.h>

class MusicManager : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

    Q_PROPERTY(
        QVariantList tracks READ tracks NOTIFY tracksChanged
    )
    Q_PROPERTY(
        bool scanning READ scanning NOTIFY scanningChanged
    )
    Q_PROPERTY(
        int userId READ userId WRITE setUserId NOTIFY libraryViewChanged
    )
    Q_PROPERTY(
        QVariantList playlistGroups READ playlistGroups NOTIFY libraryViewChanged
    )
    Q_PROPERTY(
        int likedSongCount READ likedSongCount NOTIFY libraryViewChanged
    )
    Q_PROPERTY(
        QVariantList albums READ albums NOTIFY libraryViewChanged
    )
    Q_PROPERTY(
        QVariantList artists READ artists NOTIFY libraryViewChanged
    )
    Q_PROPERTY(
        QVariantList displayedTracks READ displayedTracks NOTIFY libraryViewChanged
    )
    Q_PROPERTY(
        QString viewMode READ viewMode NOTIFY libraryViewChanged
    )
    Q_PROPERTY(
        QString selectionTitle READ selectionTitle NOTIFY libraryViewChanged
    )
    Q_PROPERTY(
        bool hasSelection READ hasSelection NOTIFY libraryViewChanged
    )

public:

    explicit MusicManager(const QSqlDatabase& database, const QString& coverCacheDir = QString());
    ~MusicManager() override;
    static auto create(QQmlEngine* qmlEngine, QJSEngine* jsEngine) -> MusicManager*;
    static void setInstance(MusicManager* instance);

    auto tracks() const -> QVariantList;
    auto scanning() const -> bool;
    Q_INVOKABLE auto refreshTracks() -> bool;
    Q_INVOKABLE void scanMusic();
    Q_INVOKABLE auto trackIndexForSource(const QUrl& source) const -> int;
    Q_INVOKABLE auto trackIndexForId(int trackId) const -> int;

    auto userId() const -> int
    {
        return userId_;
    }
    void setUserId(int userId);
    auto playlistGroups() const -> QVariantList
    {
        return playlistGroups_;
    }
    auto likedSongCount() const -> int
    {
        return likedSongCount_;
    }
    Q_INVOKABLE void openPlaylist(int playlistId);
    Q_INVOKABLE auto createPlaylist(const QString& name) -> bool;
    Q_INVOKABLE auto addToPlaylist(int playlistId, int trackId) -> bool;
    Q_INVOKABLE auto toggleFavorite(int trackId) -> bool;
    Q_INVOKABLE auto trackForSource(const QUrl& source) const -> QVariantMap;

    auto albums() const -> QVariantList
    {
        return albums_;
    }
    auto artists() const -> QVariantList
    {
        return artists_;
    }
    auto displayedTracks() const -> QVariantList
    {
        return displayedTracks_;
    }
    auto viewMode() const -> QString
    {
        return viewMode_;
    }
    auto selectionTitle() const -> QString
    {
        return selectionTitle_;
    }
    auto hasSelection() const -> bool
    {
        return !selectionKey_.isEmpty();
    }

    Q_INVOKABLE void setViewMode(const QString& mode);
    Q_INVOKABLE void openAlbum(const QString& key);
    Q_INVOKABLE void openArtist(const QString& key);
    Q_INVOKABLE void backToGroups();

    auto addMusicSource(const QString& folderPath, QString* errorMessage = nullptr) -> bool;
    auto scanAllSources(
        QString* errorMessage = nullptr,
        MusicScanReport* report = nullptr,
        bool forceRefresh = false
    ) -> bool;
    auto scanSource(
        const QString& folderPath,
        QString* errorMessage = nullptr,
        MusicScanReport* report = nullptr,
        bool forceRefresh = false
    ) -> bool;
    auto getAllTracks(int userId = 0, QString* errorMessage = nullptr) const -> QList<MusicTrack>;

signals:
    void tracksChanged();
    void scanningChanged();
    void libraryViewChanged();
    void notificationRequested(const QString& title, const QString& message);

private:

    auto cacheCover(const QByteArray& imageData) const -> QString;
    void rebuildLibraryViews();
    void updateDisplayedTracks();
    void openGroup(const QString& mode, const QString& key);

    static inline MusicManager* s_instance = nullptr;
    QVariantList tracks_;
    int userId_ = 0;
    int likedSongCount_ = 0;
    QVariantList playlistGroups_;
    QVariantList albums_;
    QVariantList artists_;
    QVariantList displayedTracks_;
    QString viewMode_ = QStringLiteral("all");
    QString selectionKey_;
    QString selectionTitle_;
    bool scanning_ = false;
    QFutureWatcher<QString> scanWatcher_;
    QSqlDatabase database_;
    QString coverCacheDir_;
};

#endif
