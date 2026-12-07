#include "../../includes/core/AuthManager.hpp"

#include <QSqlQuery>
#include <QSqlError>
#include <QVariant>
#include <QByteArray>
#include <QRegularExpression>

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
    const QString& firstName,
    const QString& lastName,
    const QString& email,
    const QString& username,
    const QString& password,
    QString* errorMessage
    )
{
    QString cleanFirstName = firstName.trimmed();
    QString cleanLastName = lastName.trimmed();
    QString cleanEmail = email.trimmed().toLower();
    QString cleanUsername = username.trimmed();

    if (cleanFirstName.isEmpty() ||
        cleanLastName.isEmpty() ||
        cleanEmail.isEmpty() ||
        cleanUsername.isEmpty() ||
        password.isEmpty()) {

        if (errorMessage)
            *errorMessage = "Please fill in all fields.";
        return false;
    }

    if (cleanUsername.length() < 3 ||
        cleanUsername.length() > 32) {

        if (errorMessage)
            *errorMessage = "Username must contain between 3 and 32 characters.";
        return false;
    }

    QRegularExpression emailRegex(
        R"(^[A-Za-z0-9._%+-]+@[A-Za-z0-9.-]+\.[A-Za-z]{2,}$)"
        );

    if (!emailRegex.match(cleanEmail).hasMatch()) {
        if (errorMessage)
            *errorMessage = "Please enter a valid email address.";
        return false;
    }

    if (password.length() < 8) {
        if (errorMessage)
            *errorMessage = "Password must contain at least 8 characters.";
        return false;
    }

    if (userExists(cleanUsername)) {
        if (errorMessage)
            *errorMessage = "Username already taken.";
        return false;
    }

    QSqlQuery emailQuery(database_.database());

    emailQuery.prepare(
        "SELECT id FROM users WHERE email = :email"
        );

    emailQuery.bindValue(":email", cleanEmail);

    if (!emailQuery.exec()) {
        if (errorMessage)
            *errorMessage = emailQuery.lastError().text();
        return false;
    }

    if (emailQuery.next()) {
        if (errorMessage)
            *errorMessage = "Email address already registered.";
        return false;
    }

    if (sodium_init() < 0) {
        if (errorMessage)
            *errorMessage = "Security initialization failed.";
        return false;
    }

    QByteArray passwordBytes = password.toUtf8();
    char passwordHash[crypto_pwhash_STRBYTES];

    if (crypto_pwhash_str(
            passwordHash,
            passwordBytes.constData(),
            static_cast<unsigned long long>(passwordBytes.size()),
            crypto_pwhash_OPSLIMIT_INTERACTIVE,
            crypto_pwhash_MEMLIMIT_INTERACTIVE
            ) != 0) {

        sodium_memzero(passwordBytes.data(), passwordBytes.size());

        if (errorMessage)
            *errorMessage = "Could not secure the password.";
        return false;
    }

    QSqlQuery query(database_.database());

    query.prepare(R"(
        INSERT INTO users (
            first_name,
            last_name,
            email,
            username,
            password
        )
        VALUES (
            :first_name,
            :last_name,
            :email,
            :username,
            :password
        )
    )");

    query.bindValue(":first_name", cleanFirstName);
    query.bindValue(":last_name", cleanLastName);
    query.bindValue(":email", cleanEmail);
    query.bindValue(":username", cleanUsername);
    query.bindValue(":password", QString::fromLatin1(passwordHash));

    bool success = query.exec();

    sodium_memzero(passwordBytes.data(), passwordBytes.size());
    sodium_memzero(passwordHash, sizeof(passwordHash));

    if (!success) {
        if (errorMessage)
            *errorMessage =
                "Account creation failed: " +
                query.lastError().text();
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
            *errorMessage = "Please fill out all fields.";
        }
        return false;
    }

    if (sodium_init() < 0) {
        if (errorMessage) {
            *errorMessage = "Fail to initialize security system";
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
            *errorMessage = "Incorrect username or password.";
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
            *errorMessage = "Incorrect username or password.";
        }
        return false;
    }
    return true;
}
