#ifndef NETWORKSOURCEMANAGER_HPP
#define NETWORKSOURCEMANAGER_HPP

#include <QString>
//#include <QWidget>

class NetworkSourceManager
{
public:
    explicit NetworkSourceManager(QWidget *parent = nullptr);

    bool connectSMB(
        const QString &server,
        const QString &share,
        const QString &username,
        QString *mountPath = nullptr,
        QString *errorMessage = nullptr
    );
    bool disconnectSMB(
        const QString &mountPath,
        QString *errorMessage = nullptr
    );
    bool isNetworkAvailable(const QString &mountPath) const;

private:
    QWidget *parentWidget_;
};

#endif