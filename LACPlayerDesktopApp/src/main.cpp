// #include <QGuiApplication>
#include "core/AuthManager.hpp"
#include "core/DatabaseManager.hpp"
#include "core/PlayerManager.hpp"
#include "core/QueueManager.hpp"
#include "core/musicManager/MusicManager.hpp"
#include "core/PodcastManager.hpp"

#include <QApplication>
#include <QMessageBox>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickWindow>
#include <QSGRendererInterface>
#include <clocale>

auto main(
    int argc, char* argv[]
) -> int
{
    QQuickWindow::setGraphicsApi(QSGRendererInterface::OpenGL);

    QApplication app(argc, argv);

    std::setlocale(LC_NUMERIC, "C");

    QCoreApplication::setOrganizationName("LACPlayer");
    QCoreApplication::setApplicationName("LACPlayer");

    DatabaseManager database;

    QString errorMessage;

    if (!database.initialize(&errorMessage))
    {
        QMessageBox::critical(
            nullptr, "Database Error", "Fail to initialize database :\n" + errorMessage
        );

        return 1;
    }

    AuthManager authManager(database);
    AuthManager::setInstance(&authManager);

    PlayerManager playerManager(nullptr);
    PlayerManager::setInstance(&playerManager);
    if (!playerManager.initializePersistence(database.database(), &errorMessage))
    {
        QMessageBox::critical(nullptr, "Playback Database Error", errorMessage);
        return 1;
    }

    MusicManager musicManager(database.database());
    MusicManager::setInstance(&musicManager);

    QueueManager queueManager(playerManager);
    QueueManager::setInstance(&queueManager);

    PodcastManager podcastManager(database.database());
    PodcastManager::setInstance(&podcastManager);

    QQmlApplicationEngine engine;

    // MainWindow window(authManager, database.database());
    // window.show();

    engine.loadFromModule("LACPlayerModule", "Main");

    if (engine.rootObjects().isEmpty())
        return 1;

    const auto applyProfile = [&]() -> void {
        queueManager.clear();
        const bool profileReady = playerManager.setUserId(authManager.currentUserId());
        musicManager.setUserId(authManager.currentUserId());

        if (profileReady)
            playerManager.restoreSession();
    };

    QObject::connect(
        &authManager, &AuthManager::currentUserIdChanged, &playerManager, applyProfile
    );

    QObject::connect(
        &app, &QCoreApplication::aboutToQuit, &playerManager, &PlayerManager::savePlaybackState
    );

    applyProfile();

    return app.exec();
}
