//#include <QGuiApplication>
#include <QApplication>
#include <QQmlApplicationEngine>
#include <QMessageBox>
#include <QQmlContext>
#include <QQuickWindow>
#include <QSGRendererInterface>  
#include <clocale>

#include "core/DatabaseManager.hpp"
#include "core/AuthManager.hpp"
#include "core/PlayerManager.hpp"
#include "core/musicManager/MusicManager.hpp"
#include "core/QueueManager.hpp"

int main(int argc, char *argv[])
{
    QQuickWindow::setGraphicsApi(QSGRendererInterface::OpenGL);

    QApplication app(argc, argv);

    std::setlocale(LC_NUMERIC, "C");

    QCoreApplication::setOrganizationName("LACPlayer");
    QCoreApplication::setApplicationName("LACPlayer");

    DatabaseManager database;

    QString errorMessage;

    if (!database.initialize(&errorMessage)) {
        QMessageBox::critical(
            nullptr,
            "Database Error",
            "Fail to initialize database :\n"
                + errorMessage
            );

        return 1;
    }

    AuthManager authManager(database);
    AuthManager::setInstance(&authManager);

    PlayerManager playerManager(nullptr);
    PlayerManager::setInstance(&playerManager);

    MusicManager musicManager(database.database());
    MusicManager::setInstance(&musicManager);

    QObject::connect(
        &authManager,
        &AuthManager::currentUserIdChanged,
        &musicManager,
        [&authManager, &musicManager]() {
            musicManager.setUserId(authManager.currentUserId());
        }
    );

    QueueManager queueManager(playerManager);
    QueueManager::setInstance(&queueManager);

    QQmlApplicationEngine engine;

    //MainWindow window(authManager, database.database());
    //window.show();

    engine.loadFromModule("LACPlayerModule", "Main");

    return app.exec();
}
