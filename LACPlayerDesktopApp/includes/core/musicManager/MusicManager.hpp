#ifndef MUSICMANAGER_HPP
#define MUSICMANAGER_HPP

#include "MusicStruct.hpp"

#include <QByteArray>
#include <QFutureWatcher>
#include <QList>
#include <QObject>
#include <QQmlEngine>
#include <QSqlDatabase>
#include <QVariantList>
#include <QtQml/qqmlregistration.h>
#include <QUrl>

class MusicManager : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

    Q_PROPERTY(QVariantList tracks READ tracks NOTIFY tracksChanged)
    Q_PROPERTY(bool scanning READ scanning NOTIFY scanningChanged)

public:
    explicit MusicManager(const QSqlDatabase &database, const QString &coverCacheDir = QString());
    ~MusicManager() override;
    static MusicManager *create(QQmlEngine *qmlEngine, QJSEngine *jsEngine);
    static void setInstance(MusicManager *instance);

    QVariantList tracks() const;
    bool scanning() const;
    Q_INVOKABLE bool refreshTracks();
    Q_INVOKABLE void scanMusic();
    Q_INVOKABLE int trackIndexForSource(const QUrl &source) const;

    bool addMusicSource(const QString &folderPath, QString *errorMessage = nullptr);
    bool scanAllSources(QString *errorMessage = nullptr,
                        MusicScanReport *report = nullptr, bool forceRefresh = false);
    bool scanSource(const QString &folderPath, QString *errorMessage = nullptr,
                    MusicScanReport *report = nullptr, bool forceRefresh = false);
    QList<MusicTrack> getAllTracks(int userId = 0, QString *errorMessage = nullptr) const;

signals:
    void tracksChanged();
    void scanningChanged();
    void notificationRequested(const QString &title, const QString &message);

private:
    QString cacheCover(const QByteArray &imageData) const;

    static inline MusicManager *s_instance = nullptr;
    QVariantList tracks_;
    bool scanning_ = false;
    QFutureWatcher<QString> scanWatcher_;
    QSqlDatabase database_;
    QString coverCacheDir_;
};

#endif
