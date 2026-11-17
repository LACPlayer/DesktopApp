#include "AuthManager.hpp"

#include <QSqlQuery>
#include <QSqlError>
#include <QVariant>
#include <QByteArray>

#include <sodium.h>

AuthManager::AuthManager(DatabaseManager& database)
    : database_(database)
{
}

bool AuthManager::userExists(const QString& username)
{
    QSqlQuery query(database_.database());

    query.prepare(
        "SELECT id FROM users WHERE username = :username"
        );

    query.bindValue(":username", username.trimmed());

    if (!query.exec()) {
        return false;
    }
    return query.next();
}


bool AuthManager::registerUser(
    const QString& username,
    const QString& password,
    QString* errorMessage
    )
{
    QString cleanUsername = username.trimmed();

    if (cleanUsername.length() < 3 ||
        cleanUsername.length() > 32) {
        if (errorMessage) {
            *errorMessage =
                "The username must be between 3 and 32 characters long.";
        }
        return false;
    }

    if (password.length() < 8) {
        if (errorMessage) {
            *errorMessage =
                "The password must be at least 8 characters long.";
        }
        return false;
    }

    if (userExists(cleanUsername)) {
        if (errorMessage) {
            *errorMessage =
                "Username already taken.";
        }
        return false;
    }

    if (sodium_init() < 0) {
        if (errorMessage) {
            *errorMessage =
                "Fail to initialize security system";
        }
        return false;
    }

    QByteArray passwordBytes = password.toUtf8();

    char passwordHash[crypto_pwhash_STRBYTES];

    if (crypto_pwhash_str_alg(
            passwordHash,
            passwordBytes.constData(),
            static_cast<unsigned long long>(passwordBytes.size()),
            crypto_pwhash_OPSLIMIT_INTERACTIVE,
            crypto_pwhash_MEMLIMIT_INTERACTIVE,
            crypto_pwhash_ALG_ARGON2ID13
            ) != 0) {

        sodium_memzero(passwordBytes.data(), passwordBytes.size());

        if (errorMessage) {
            *errorMessage =
                "Impossible de sécuriser le mot de passe.";
        }
        return false;
    }

    QSqlQuery query(database_.database());

    query.prepare(
        "INSERT INTO users (username, password) "
        "VALUES (:username, :password)"
        );

    query.bindValue(":username", cleanUsername);
    query.bindValue(":password", QString::fromLatin1(passwordHash));

    bool success = query.exec();

    sodium_memzero(passwordBytes.data(), passwordBytes.size());
    sodium_memzero(passwordHash, sizeof(passwordHash));

    if (!success) {
        if (errorMessage) {
            *errorMessage =
                "Error when creating account : "
                + query.lastError().text();
        }
        return false;
    }
    return true;
}


bool AuthManager::loginUser(
    const QString& username,
    const QString& password,
    QString* errorMessage
    )
{
    QString cleanUsername = username.trimmed();

    if (cleanUsername.isEmpty() || password.isEmpty()) {
        if (errorMessage) {
            *errorMessage =
                "Please fill out all fields.";
        }
        return false;
    }

    if (sodium_init() < 0) {
        if (errorMessage) {
            *errorMessage =
                "Fail to initialize security system";
        }
        return false;
    }

    QSqlQuery query(database_.database());

    query.prepare(
        "SELECT password FROM users "
        "WHERE username = :username"
        );

    query.bindValue(":username", cleanUsername);

    if (!query.exec()) {
        if (errorMessage) {
            *errorMessage =
                "Erreur lors de la vérification du compte : "
                + query.lastError().text();
        }
        return false;
    }

    if (!query.next()) {
        if (errorMessage) {
            *errorMessage =
                "Incorrect username or password.";
        }
        return false;
    }

    QByteArray storedHash = query.value(0).toString().toLatin1();

    QByteArray passwordBytes = password.toUtf8();

    bool valid = crypto_pwhash_str_verify(
                     storedHash.constData(),
                     passwordBytes.constData(),
                     static_cast<unsigned long long>(passwordBytes.size())
                     ) == 0;

    sodium_memzero(passwordBytes.data(), passwordBytes.size());

    if (!valid) {
        if (errorMessage) {
            *errorMessage =
                "Incorrect username or password.";
        }
        return false;
    }
    return true;
}
