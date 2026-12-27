#ifndef ZEROCONFMANAGER_HPP
#define ZEROCONFMANAGER_HPP

#include <QObject>
#include <QProcess>

class ZeroConfManager : public QObject
{
    Q_OBJECT

public:

    explicit ZeroConfManager(QObject* parent = nullptr);
    ~ZeroConfManager() override;

    auto start(quint16 port) -> bool;
    void stop();
    auto isRunning() const -> bool;

signals:
    void publicationFailed(const QString& message);

private:

    QProcess* process_ = nullptr;
};

#endif
