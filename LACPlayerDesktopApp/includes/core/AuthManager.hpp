#ifndef AUTHMANAGER_HPP
#define AUTHMANAGER_HPP

#include "DatabaseManager.hpp"

#include <QObject>
#include <QQmlEngine>
#include <QString>
#include <QtQml/qqmlregistration.h>

class AuthManager : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

    Q_PROPERTY(
        int currentUserId READ currentUserId NOTIFY currentUserIdChanged
    )

public:

    explicit AuthManager(DatabaseManager& database);

    static AuthManager* create(QQmlEngine* qmlEngine, QJSEngine* jsEngine);
    static void setInstance(AuthManager* instance);
    int currentUserId() const;

    Q_INVOKABLE QString registerUser(
        const QString& firstName,
        const QString& lastName,
        const QString& email,
        const QString& username,
        const QString& password
    );

    Q_INVOKABLE QString loginUser(const QString& username, const QString& password);

signals:
    void currentUserIdChanged();

private:

    bool userExists(const QString& username);

    DatabaseManager& database_;
    static inline AuthManager* s_instance;
    int currentUserId_ = 0;
};

#endif
