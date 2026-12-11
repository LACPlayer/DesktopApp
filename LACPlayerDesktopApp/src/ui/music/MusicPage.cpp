#include "../../../includes/ui/music/MusicPage.hpp"
#include "../../../includes/ui/common/SideBar.hpp"
#include "../../../includes/core/MusicManager.hpp"

#include <QHBoxLayout>
#include <QQuickWidget>
#include <QQmlContext>
#include <QUrl>
#include <QDebug>
#include <QVariantMap>
#include <QTime>
#include <QQuickItem>
#include <QMessageBox>
#include <QMimeDatabase>

MusicPage::MusicPage(QSqlDatabase &database, QWidget *parent)
    : QWidget(parent),
      database_(database)
{
    musicManager_ = new MusicManager(database_);

    loadTracks();
    setupUI();
}

void MusicPage::setupUI()
{
    auto *rootLayout = new QHBoxLayout(this);
    rootLayout->setContentsMargins(0, 0, 0, 0);
    rootLayout->setSpacing(0);

    sidebar_ = new Sidebar(this);

    connect(sidebar_, &Sidebar::navigationRequested, this, &MusicPage::navigationRequested);
    connect(sidebar_, &Sidebar::profileRequested, this, &MusicPage::profileRequested);
    connect(sidebar_, &Sidebar::logoutRequested, this, &MusicPage::logoutRequested);

    sidebar_->setActiveSection("Music");
    rootLayout->addWidget(sidebar_);

    quickWidget_ = new QQuickWidget(this);
    quickWidget_->setResizeMode(QQuickWidget::SizeRootObjectToView);
    quickWidget_->rootContext()->setContextProperty("musicTracks", tracks_);
    quickWidget_->rootContext()->setContextProperty("musicPageBridge", this);
    quickWidget_->setSource(QUrl("qrc:/qml/pages/music/MusicPage.qml"));

    if (quickWidget_->status() == QQuickWidget::Error) {
        for (const QQmlError &error : quickWidget_->errors()) {
            qWarning() << error.toString();
        }
    }

    rootLayout->addWidget(quickWidget_, 1);
}

void MusicPage::loadTracks()
{
    QString errorMessage;

    const QList<MusicTrack> tracks = musicManager_->getAllTracks(&errorMessage);

    tracks_.clear();

    QMimeDatabase mimeDatabase;

    for (const MusicTrack &track : tracks) {
        QVariantMap trackData;

        trackData.insert("id", track.id);
        trackData.insert("title", track.title);
        trackData.insert("artist", track.artist);
        trackData.insert("album", track.album);
        trackData.insert("genre", track.genre);
        trackData.insert("duration", QTime(0, 0).addMSecs(track.durationMs).toString("m:ss"));
        trackData.insert("filePath", track.filePath);

        QString coverImageUrl;

        if (!track.coverImage.isEmpty()) {
            const QString mimeType = mimeDatabase.mimeTypeForData(track.coverImage).name();
            const QString base64Image = QString::fromLatin1(track.coverImage.toBase64());

            coverImageUrl = QString("data:%1;base64,%2").arg(mimeType, base64Image);
        }
        trackData.insert("coverImageUrl", coverImageUrl);

        tracks_.append(trackData);
    }

    if (!errorMessage.isEmpty()) {
        qWarning() << "Unable to load music tracks:" << errorMessage;
    }

    qDebug() << "Music tracks loaded:" << tracks_.size();
}

void MusicPage::setActiveSection(const QString &section)
{
    if (sidebar_) {
        sidebar_->setActiveSection(section);
    }
}

void MusicPage::scanMusic()
{
    QString errorMessage;

    if (!musicManager_->scanAllSources(&errorMessage)) {
        QMessageBox::warning(this, "Music Scan", errorMessage);
        return;
    }

    refreshTracks();
}

void MusicPage::refreshTracks()
{
    loadTracks();

    if (quickWidget_ && quickWidget_->rootObject()) {
        quickWidget_->rootObject()->setProperty("tracks", tracks_);
    }
}
