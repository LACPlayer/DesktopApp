#include "../../includes/core/PairingManager.hpp"

#include <QRandomGenerator>

PairingManager::PairingManager() {}

auto PairingManager::generateCode() -> QString
{
    int randomNumber = QRandomGenerator::system()->bounded(100000, 1000000);

    currentCode_ = QString::number(randomNumber);

    expirationTime_ = QDateTime::currentDateTimeUtc().addSecs(CODE_VALIDITY_SECONDS);

    return currentCode_;
}

auto PairingManager::validateCode(
    const QString& code
) -> bool
{
    if (!isCodeActive())
    {
        return false;
    }

    if (code.trimmed() != currentCode_)
    {
        return false;
    }

    invalidate();

    return true;
}

auto PairingManager::isCodeActive() const -> bool
{
    return !currentCode_.isEmpty() && QDateTime::currentDateTimeUtc() < expirationTime_;
}

auto PairingManager::remainingSeconds() const -> int
{
    if (!isCodeActive())
    {
        return 0;
    }

    return static_cast<int>(QDateTime::currentDateTimeUtc().secsTo(expirationTime_));
}

void PairingManager::invalidate()
{
    currentCode_.clear();
    expirationTime_ = QDateTime();
}
