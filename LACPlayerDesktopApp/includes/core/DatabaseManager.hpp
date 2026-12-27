#ifndef DATABASEMANAGER_HPP
#define DATABASEMANAGER_HPP

#include <QSqlDatabase>
#include <QString>

class DatabaseManager
{
public:

    DatabaseManager();

    bool initialize(QString* errorMessage = nullptr);

    QSqlDatabase& database();

private:

    QSqlDatabase database_;
};

#endif
