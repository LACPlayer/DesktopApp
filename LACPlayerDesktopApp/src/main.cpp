//#include <QGuiApplication>
#include <QApplication>
#include <QQmlApplicationEngine>
#include <QMessageBox>
#include <QQmlContext>

#include "core/DatabaseManager.hpp"
#include "core/AuthManager.hpp"
#include "core/musicManager/MusicManager.hpp"

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    QQmlApplicationEngine engine;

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

    MusicManager musicManager(database.database());
    MusicManager::setInstance(&musicManager);

    //MainWindow window(authManager, database.database());
    //window.show();

    engine.loadFromModule("LACPlayerModule", "Main");

    return app.exec();
}
