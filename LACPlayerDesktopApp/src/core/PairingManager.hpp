#ifndef PAIRINGMANAGER_HPP
#define PAIRINGMANAGER_HPP

#include <QString>
#include <QDateTime>

class PairingManager
{
public:
    PairingManager();

    QString generateCode();
    bool validateCode(const QString &code);
    bool isCodeActive() const;
    int remainingSeconds() const;
    void invalidate();

private:
    QString currentCode_;
    QDateTime expirationTime_;

    static constexpr int CODE_VALIDITY_SECONDS = 120;
};

#endif
