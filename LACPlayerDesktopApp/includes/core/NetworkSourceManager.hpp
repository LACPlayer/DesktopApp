#ifndef NETWORKSOURCEMANAGER_HPP
#define NETWORKSOURCEMANAGER_HPP

#include <QString>

class NetworkSourceManager
{
public:

    explicit NetworkSourceManager(QWidget* parent = nullptr);

    auto connectSMB(
        const QString& server,
        const QString& share,
        const QString& username,
        QString* mountPath = nullptr,
        QString* errorMessage = nullptr
    ) -> bool;
    auto disconnectSMB(const QString& mountPath, QString* errorMessage = nullptr) -> bool;
    auto isNetworkAvailable(const QString& mountPath) const -> bool;

private:

    QWidget* parentWidget_;
};

#endif
