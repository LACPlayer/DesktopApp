#ifndef PAIRINGMANAGER_HPP
#define PAIRINGMANAGER_HPP

#include <QDateTime>
#include <QString>

class PairingManager
{
public:

    PairingManager();

    auto generateCode() -> QString;
    auto validateCode(const QString& code) -> bool;
    auto isCodeActive() const -> bool;
    auto remainingSeconds() const -> int;
    void invalidate();

private:

    QString currentCode_;
    QDateTime expirationTime_;

    static constexpr int CODE_VALIDITY_SECONDS = 120;
};

#endif
