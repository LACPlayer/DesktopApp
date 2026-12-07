#include "../../includes/core/PairingManager.hpp"

#include <QRandomGenerator>

PairingManager::PairingManager()
{
}

QString PairingManager::generateCode()
{
    int randomNumber = QRandomGenerator::system()->bounded(
        100000,
        1000000
    );

    currentCode_ = QString::number(randomNumber);

    expirationTime_ = QDateTime::currentDateTimeUtc().addSecs(
        CODE_VALIDITY_SECONDS
    );

    return currentCode_;
}

bool PairingManager::validateCode(const QString &code)
{
    if (!isCodeActive()) {
        return false;
    }

    if (code.trimmed() != currentCode_) {
        return false;
    }

    invalidate();

    return true;
}

bool PairingManager::isCodeActive() const
{
    return !currentCode_.isEmpty()
        && QDateTime::currentDateTimeUtc() < expirationTime_;
}

int PairingManager::remainingSeconds() const
{
    if (!isCodeActive()) {
        return 0;
    }

    return static_cast<int>(
        QDateTime::currentDateTimeUtc().secsTo(expirationTime_)
    );
}

void PairingManager::invalidate()
{
    currentCode_.clear();
    expirationTime_ = QDateTime();
}
