#include <QApplication>
#include <QMessageBox>

#include "../includes/ui/MainWindow.hpp"
#include "../includes/core/DatabaseManager.hpp"
#include "../includes/core/AuthManager.hpp"

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);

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

    MainWindow window(authManager, database.database());
    window.show();

    return app.exec();
}
