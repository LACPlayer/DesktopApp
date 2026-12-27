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

    static auto create(QQmlEngine* qmlEngine, QJSEngine* jsEngine) -> AuthManager*;
    static void setInstance(AuthManager* instance);
    auto currentUserId() const -> int;

    Q_INVOKABLE auto registerUser(
        const QString& firstName,
        const QString& lastName,
        const QString& email,
        const QString& username,
        const QString& password
    ) -> QString;

    Q_INVOKABLE auto loginUser(const QString& username, const QString& password) -> QString;

signals:
    void currentUserIdChanged();

private:

    auto userExists(const QString& username) -> bool;

    DatabaseManager& database_;
    static inline AuthManager* s_instance;
    int currentUserId_ = 0;
};

#endif
