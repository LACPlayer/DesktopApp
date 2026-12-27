#ifndef DATABASEMANAGER_HPP
#define DATABASEMANAGER_HPP

#include <QSqlDatabase>
#include <QString>

class DatabaseManager
{
public:

    DatabaseManager();

    auto initialize(QString* errorMessage = nullptr) -> bool;

    auto database() -> QSqlDatabase&;

private:

    QSqlDatabase database_;
};

#endif
