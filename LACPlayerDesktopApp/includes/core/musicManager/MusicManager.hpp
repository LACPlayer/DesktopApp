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
    static MusicManager* create(QQmlEngine* qmlEngine, QJSEngine* jsEngine);
    static void setInstance(MusicManager* instance);

    QVariantList tracks() const;
    bool scanning() const;
    Q_INVOKABLE bool refreshTracks();
    Q_INVOKABLE void scanMusic();
    Q_INVOKABLE int trackIndexForSource(const QUrl& source) const;
    Q_INVOKABLE int trackIndexForId(int trackId) const;

    int userId() const
    {
        return userId_;
    }
    void setUserId(int userId);
    QVariantList playlistGroups() const
    {
        return playlistGroups_;
    }
    int likedSongCount() const
    {
        return likedSongCount_;
    }
    Q_INVOKABLE void openPlaylist(int playlistId);
    Q_INVOKABLE bool createPlaylist(const QString& name);
    Q_INVOKABLE bool addToPlaylist(int playlistId, int trackId);
    Q_INVOKABLE bool toggleFavorite(int trackId);
    Q_INVOKABLE QVariantMap trackForSource(const QUrl& source) const;

    QVariantList albums() const
    {
        return albums_;
    }
    QVariantList artists() const
    {
        return artists_;
    }
    QVariantList displayedTracks() const
    {
        return displayedTracks_;
    }
    QString viewMode() const
    {
        return viewMode_;
    }
    QString selectionTitle() const
    {
        return selectionTitle_;
    }
    bool hasSelection() const
    {
        return !selectionKey_.isEmpty();
    }

    Q_INVOKABLE void setViewMode(const QString& mode);
    Q_INVOKABLE void openAlbum(const QString& key);
    Q_INVOKABLE void openArtist(const QString& key);
    Q_INVOKABLE void backToGroups();

    bool addMusicSource(const QString& folderPath, QString* errorMessage = nullptr);
    bool scanAllSources(
        QString* errorMessage = nullptr,
        MusicScanReport* report = nullptr,
        bool forceRefresh = false
    );
    bool scanSource(
        const QString& folderPath,
        QString* errorMessage = nullptr,
        MusicScanReport* report = nullptr,
        bool forceRefresh = false
    );
    QList<MusicTrack> getAllTracks(int userId = 0, QString* errorMessage = nullptr) const;

signals:
    void tracksChanged();
    void scanningChanged();
    void libraryViewChanged();
    void notificationRequested(const QString& title, const QString& message);

private:

    QString cacheCover(const QByteArray& imageData) const;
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
