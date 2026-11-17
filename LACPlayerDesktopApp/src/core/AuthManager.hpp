#ifndef AUTHMANAGER_HPP
#define AUTHMANAGER_HPP

#include <QString>

#include "DatabaseManager.hpp"

class AuthManager
{
public:
    explicit AuthManager(DatabaseManager& database);

    bool registerUser(
        const QString& username,
        const QString& password,
        QString* errorMessage = nullptr
        );

    bool loginUser(
        const QString& username,
        const QString& password,
        QString* errorMessage = nullptr
        );

    bool userExists(const QString& username);

private:
    DatabaseManager& database_;
};

#endif