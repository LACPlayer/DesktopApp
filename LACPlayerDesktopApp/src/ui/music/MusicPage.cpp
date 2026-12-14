#include "../../../includes/ui/music/MusicPage.hpp"
#include "../../../includes/ui/common/SideBar.hpp"
#include "../../../includes/core/MusicManager.hpp"

#include <QDebug>
#include <QFileInfo>
#include <QFutureWatcher>
#include <QHBoxLayout>
#include <QMessageBox>
#include <QQmlContext>
#include <QQmlError>
#include <QQuickWidget>
#include <QUrl>
#include <QVariantMap>
#include <QSqlError>
#include <QSqlQuery>
#include <QUuid>
#include <QtConcurrentRun>

namespace {
struct ScanResult {
    bool success = false;
    QString error;
    MusicScanReport report;
};

ScanResult scanLibrary(const QString &databasePath)
{
    ScanResult result;
    const QString name = "music-scan-" + QUuid::createUuid().toString(QUuid::WithoutBraces);
    {
        auto database = QSqlDatabase::addDatabase("QSQLITE", name);
        database.setDatabaseName(databasePath);
        database.setConnectOptions("QSQLITE_BUSY_TIMEOUT=5000");
        if (!database.open()) {
            result.error = database.lastError().text();
        } else {
            QSqlQuery query(database);
            if (!query.exec("PRAGMA foreign_keys = ON")) {
                result.error = query.lastError().text();
            } else if (!query.exec("SELECT COUNT(*) FROM music_sources")) {
                result.error = query.lastError().text();
            } else if (!query.next()) {
                result.error = "Unable to read music sources.";
            } else if (query.value(0).toInt() == 0) {
                result.error = "No music source configured. Add a music folder in Settings first.";
            } else {
                query.finish();
                MusicManager manager(database);
                result.success = manager.scanAllSources(&result.error, &result.report, true);
            }
        }
        database.close();
    }
    QSqlDatabase::removeDatabase(name);
    return result;
}
}

MusicPage::MusicPage(QSqlDatabase &database, QWidget *parent)
    : QWidget(parent), database_(database),
      musicManager_(std::make_unique<MusicManager>(database_))
{
    QString error;
    if (!loadTracks(&error))
        qWarning() << "Unable to load music tracks:" << error;
    setupUI();
}

MusicPage::~MusicPage()
{
    delete quickWidget_;
}

void MusicPage::setupUI()
{
    auto *layout = new QHBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);

    sidebar_ = new Sidebar(this);
    connect(sidebar_, &Sidebar::navigationRequested, this, &MusicPage::navigationRequested);
    connect(sidebar_, &Sidebar::profileRequested, this, &MusicPage::profileRequested);
    connect(sidebar_, &Sidebar::logoutRequested, this, &MusicPage::logoutRequested);
    sidebar_->setActiveSection("Music");
    layout->addWidget(sidebar_);

    quickWidget_ = new QQuickWidget(this);
    quickWidget_->setResizeMode(QQuickWidget::SizeRootObjectToView);
    quickWidget_->setFocusPolicy(Qt::StrongFocus);
    quickWidget_->rootContext()->setContextProperty("musicPageBridge", this);
    quickWidget_->setSource(QUrl(QStringLiteral("qrc:/qml/pages/music/MusicPage.qml")));

    if (quickWidget_->status() == QQuickWidget::Error) {
        for (const QQmlError &error : quickWidget_->errors())
            qWarning() << error.toString();
    }
    layout->addWidget(quickWidget_, 1);
}

bool MusicPage::loadTracks(QString *errorMessage)
{
    QString error;
    const auto tracks = musicManager_->getAllTracks(0, &error);
    if (!error.isEmpty()) {
        if (errorMessage)
            *errorMessage = error;
        return false;
    }

    QVariantList nextTracks;
    nextTracks.reserve(tracks.size());
    for (const MusicTrack &track : tracks) {
        const qint64 seconds = qMax<qint64>(0, track.durationMs) / 1000;
        const QString duration = QStringLiteral("%1:%2")
            .arg(seconds / 60)
            .arg(seconds % 60, 2, 10, QLatin1Char('0'));

        QString coverUrl;
        if (!track.coverPath.isEmpty()) {
            const QFileInfo cover(track.coverPath);
            if (cover.isFile() && cover.isReadable())
                coverUrl = QUrl::fromLocalFile(cover.absoluteFilePath()).toString();
        }

        QVariantMap data;
        data.insert("id", track.id);
        data.insert("title", track.title);
        data.insert("artist", track.artist);
        data.insert("album", track.album);
        data.insert("genre", track.genre);
        data.insert("duration", duration);
        data.insert("durationMs", track.durationMs);
        data.insert("filePath", track.filePath);
        data.insert("coverImageUrl", coverUrl);
        nextTracks.append(data);
    }
    tracks_ = nextTracks;
    emit tracksChanged();
    return true;
}

void MusicPage::setActiveSection(const QString &section)
{
    if (sidebar_)
        sidebar_->setActiveSection(section);
}

void MusicPage::scanMusic()
{
    if (scanning_)
        return;
    scanning_ = true;
    emit scanningChanged();

    auto *watcher = new QFutureWatcher<ScanResult>(this);
    connect(watcher, &QFutureWatcher<ScanResult>::finished, this, [this, watcher]() {
        const ScanResult result = watcher->result();
        watcher->deleteLater();
        scanning_ = false;
        emit scanningChanged();
        refreshTracks();
        if (!result.success) {
            QMessageBox::warning(this, "Music Scan", result.error);
            return;
        }
        QMessageBox::information(this, "Scan Completed",
            QString("Your music library has been updated.\n\n"
                    "Added: %1\nRe-read / updated: %2\nUnavailable: %3\n"
                    "Tracks displayed: %4")
                .arg(result.report.added).arg(result.report.updated)
                .arg(result.report.removed).arg(tracks_.size()));
    });
    watcher->setFuture(QtConcurrent::run(scanLibrary, database_.databaseName()));
}

void MusicPage::refreshTracks()
{
    QString error;
    if (!loadTracks(&error))
        QMessageBox::warning(this, "Music Library", error);
}
