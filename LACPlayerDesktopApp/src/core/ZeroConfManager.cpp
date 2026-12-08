#include "../../includes/core/ZeroConfManager.hpp"

#include <QStandardPaths>
#include <QDebug>

ZeroConfManager::ZeroConfManager(QObject *parent)
    : QObject(parent)
{
    process_ = new QProcess(this);
    process_->setProcessChannelMode(QProcess::MergedChannels);

    connect(
        process_,
        &QProcess::readyReadStandardOutput,
        this,
        [this]() {
            const QByteArray output = process_->readAllStandardOutput();

            if (!output.isEmpty()) {
                qDebug() << "Avahi:" << output.trimmed();
            }
        }
    );

    connect(
        process_,
        &QProcess::errorOccurred,
        this,
        [this](QProcess::ProcessError error) {
            Q_UNUSED(error);

            emit publicationFailed(
                process_->errorString()
            );
        }
    );

    connect(
        process_,
        qOverload<int, QProcess::ExitStatus>(&QProcess::finished),
        this,
        [this](int exitCode, QProcess::ExitStatus status) {
            if (status == QProcess::CrashExit || exitCode != 0) {
                qWarning() << "Avahi publication stopped unexpectedly."
                           << "Exit code:" << exitCode;
            }
        }
    );
}

ZeroConfManager::~ZeroConfManager()
{
    stop();
}

bool ZeroConfManager::start(quint16 port)
{
    if (isRunning()) {
        return true;
    }

    const QString executable = QStandardPaths::findExecutable("avahi-publish-service");

    if (executable.isEmpty()) {
        emit publicationFailed(
            "avahi-publish-service was not found. "
            "Install the avahi-utils package."
        );
        return false;
    }

    const QStringList arguments = {
        "LACPlayer",
        "_lacplayer._tcp",
        QString::number(port)
    };

    process_->start(executable, arguments);

    if (!process_->waitForStarted(3000)) {
        emit publicationFailed(
            "Unable to start Avahi: " + process_->errorString()
        );
        return false;
    }

    qDebug() << "ZeroConf service started on port" << port;

    return true;
}

void ZeroConfManager::stop()
{
    if (!process_ || process_->state() == QProcess::NotRunning) {
        return;
    }

    process_->terminate();

    if (!process_->waitForFinished(1500)) {
        process_->kill();
        process_->waitForFinished(1000);
    }

    qDebug() << "ZeroConf service stopped.";
}

bool ZeroConfManager::isRunning() const
{
    return process_ &&
           process_->state() == QProcess::Running;
}
