//#include <QGuiApplication>
#include <QApplication>
#include <QQmlApplicationEngine>
#include <QMessageBox>
#include <QQmlContext>

#include "core/DatabaseManager.hpp"
#include "core/AuthManager.hpp"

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

    //MainWindow window(authManager, database.database());
    //window.show();

    engine.rootContext()->setContextProperty("authManager", &authManager);

    engine.loadFromModule("LACPlayerModule", "ApplicationWindow");

    return app.exec();
}
