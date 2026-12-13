#ifndef AUTHMANAGER_HPP
#define AUTHMANAGER_HPP

#include <QString>
#include <QObject>
#include <QQmlEngine>
#include <QtQml/qqmlregistration.h>

#include "DatabaseManager.hpp"

class AuthManager : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
public:
    explicit AuthManager(DatabaseManager& database);

    static AuthManager *create(QQmlEngine *qmlEngine, QJSEngine *jsEngine);
    static void setInstance(AuthManager *instance);

    Q_INVOKABLE QString registerUser(
        const QString& firstName,
        const QString& lastName,
        const QString& email,
        const QString& username,
        const QString& password
    );

    Q_INVOKABLE QString loginUser(
        const QString& username,
        const QString& password
    );

private:
    bool userExists(const QString& username);

    DatabaseManager& database_;
    static inline AuthManager *s_instance;
};

#endif
