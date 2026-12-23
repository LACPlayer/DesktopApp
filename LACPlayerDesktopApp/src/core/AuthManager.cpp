#include "core/AuthManager.hpp"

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

void AuthManager::setInstance(AuthManager *instance)
{
    s_instance = instance;
}

AuthManager *AuthManager::create(QQmlEngine *qmlEngine, QJSEngine *jsEngine)
{
    Q_UNUSED(qmlEngine)
    Q_UNUSED(jsEngine)
    
    QJSEngine::setObjectOwnership(s_instance, QJSEngine::CppOwnership);

    return s_instance;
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

QString AuthManager::registerUser(
    const QString& firstName,
    const QString& lastName,
    const QString& email,
    const QString& username,
    const QString& password
    )
{
    QString errorMessage = "";
    QString cleanFirstName = firstName.trimmed();
    QString cleanLastName = lastName.trimmed();
    QString cleanEmail = email.trimmed().toLower();
    QString cleanUsername = username.trimmed();

    if (cleanFirstName.isEmpty() ||
        cleanLastName.isEmpty() ||
        cleanEmail.isEmpty() ||
        cleanUsername.isEmpty() ||
        password.isEmpty())
    {

        return "Please fill in all fields.";
    }

    if (cleanUsername.length() < 3 ||
        cleanUsername.length() > 32)
    {

        return "Username must contain between 3 and 32 characters.";
    }

    QRegularExpression emailRegex(
        R"(^[A-Za-z0-9._%+-]+@[A-Za-z0-9.-]+\.[A-Za-z]{2,}$)"
        );

    if (!emailRegex.match(cleanEmail).hasMatch())
    {
        return "Please enter a valid email address.";
    }

    if (password.length() < 8)
    {
        return "Password must contain at least 8 characters.";
    }

    if (userExists(cleanUsername))
    {
        return "Username already taken.";
    }

    QSqlQuery emailQuery(database_.database());

    emailQuery.prepare(
        "SELECT id FROM users WHERE email = :email"
        );

    emailQuery.bindValue(":email", cleanEmail);

    if (!emailQuery.exec())
    {
        return emailQuery.lastError().text();
    }

    if (emailQuery.next())
    {
        return "Email address already registered.";
    }

    if (sodium_init() < 0)
    {
        return "Security initialization failed.";
    }

    QByteArray passwordBytes = password.toUtf8();
    char passwordHash[crypto_pwhash_STRBYTES];

    if (crypto_pwhash_str(
            passwordHash,
            passwordBytes.constData(),
            static_cast<unsigned long long>(passwordBytes.size()),
            crypto_pwhash_OPSLIMIT_INTERACTIVE,
            crypto_pwhash_MEMLIMIT_INTERACTIVE
            ) != 0)
    {

        sodium_memzero(passwordBytes.data(), passwordBytes.size());

        return "Could not secure the password.";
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

    if (!success)
    {
        errorMessage = "Account creation failed: " + query.lastError().text();
    }
    return errorMessage;
}

QString AuthManager::loginUser(
    const QString& username,
    const QString& password
    )
{
    QString errorMessage = "";
    QString cleanUsername = username.trimmed();

    if (cleanUsername.isEmpty() || password.isEmpty())
    {
        return "Please fill out all fields.";
    }

    if (sodium_init() < 0) {
        return "Fail to initialize security system";
    }

    QSqlQuery query(database_.database());

    query.prepare(
        "SELECT id, password FROM users "
        "WHERE username = :username"
        );

    query.bindValue(":username", cleanUsername);

    if (!query.exec())
    {
        return "Error while logging in: " + query.lastError().text();
    }

    if (!query.next())
    {
        return "Incorrect username or password.";
    }

    const int userId = query.value(0).toInt();

    QByteArray storedHash = query.value(1).toString().toLatin1();

    QByteArray passwordBytes = password.toUtf8();

    bool valid = crypto_pwhash_str_verify(
                     storedHash.constData(),
                     passwordBytes.constData(),
                     static_cast<unsigned long long>(passwordBytes.size())
                     ) == 0;

    sodium_memzero(passwordBytes.data(), passwordBytes.size());

    if (!valid)
    {
        errorMessage = "Incorrect username or password.";
    }

    if (currentUserId_ != userId) {
        currentUserId_ = userId;
        emit currentUserIdChanged();
    }

    return errorMessage;
}

int AuthManager::currentUserId() const
{
    return currentUserId_;
}
