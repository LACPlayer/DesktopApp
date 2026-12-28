//#include <QGuiApplication>
#include <QApplication>
#include <QQmlApplicationEngine>
#include <QMessageBox>
#include <QQmlContext>
#include <QHttpServer>
#include <QTcpServer>

#include "core/DatabaseManager.hpp"
#include "core/AuthManager.hpp"
#include "WebServer.hpp"
#include "InternalAPIManager.hpp"
#include "QrController.hpp"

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

    QHttpServer server;
    WebServer webServer;
    QTcpServer tcp;

    webServer.loadHashesFromFile();
    
    createAPIRoutes(server, webServer, tcp);

    engine.addImageProvider("qrcode", QrController::instance());
    engine.loadFromModule("LACPlayerModule", "Main");

    return app.exec();
}
