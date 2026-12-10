#ifndef AUTHMANAGER_HPP
#define AUTHMANAGER_HPP

#include <QString>

#include "DatabaseManager.hpp"

class AuthManager : public QObject
{
    Q_OBJECT
public:
    explicit AuthManager(DatabaseManager& database);

    bool registerUser(
        const QString& firstName,
        const QString& lastName,
        const QString& email,
        const QString& username,
        const QString& password,
        QString* errorMessage = nullptr
        );

    Q_INVOKABLE QString loginUser(
        const QString& username,
        const QString& password
        );

    bool userExists(const QString& username);

private:
    DatabaseManager& database_;
};

#endif