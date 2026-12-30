// clang-format off
#include <gio/gio.h>
#include <QThread>
#include "core/NetworkSourceManager.hpp"

#include <QDir>
#include <QFileInfo>
#include <QInputDialog>
#include <QLineEdit>
#include <QElapsedTimer>
#include <QObject>

#include <unistd.h>
// clang-format on

namespace
{

struct AuthenticationData
{
    QWidget* parent = nullptr;
    QString username;
};

struct AsyncResult
{
    GMainLoop* loop = nullptr;
    gboolean success = FALSE;
    GError* error = nullptr;
};

auto getGvfsDirectory() -> QString
{
    QString runtimeDir = qEnvironmentVariable("XDG_RUNTIME_DIR");

    if (runtimeDir.isEmpty())
    {
        runtimeDir = QString("/run/user/%1").arg(getuid());
    }

    return runtimeDir + "/gvfs";
}

auto findSMBMountPath(
    const QString& server, const QString& share
) -> QString
{
    QDir gvfsDir(getGvfsDirectory());

    if (!gvfsDir.exists())
    {
        return {};
    }

    const QString expectedPrefix =
        QString("smb-share:server=%1,share=%2").arg(server.toLower(), share.toLower());

    const QStringList directories = gvfsDir.entryList(QDir::Dirs | QDir::NoDotAndDotDot);

    for (const QString& directory : directories)
    {
        if (directory.startsWith(expectedPrefix, Qt::CaseInsensitive))
        {
            const QString path = gvfsDir.absoluteFilePath(directory);
            if (QDir(path).exists())
            {
                return path;
            }
        }
    }
    return {};
}

void onAskPassword(
    GMountOperation* operation,
    const gchar* message,
    const gchar* defaultUser,
    const gchar* defaultDomain,
    GAskPasswordFlags flags,
    gpointer userData
)
{
    auto* authData = static_cast<AuthenticationData*>(userData);

    bool usernameAccepted = false;

    QString username = QInputDialog::getText(
        authData->parent,
        "SMB Authentication - Username",
        "Enter your SMB username:",
        QLineEdit::Normal,
        defaultUser != nullptr ? QString::fromUtf8(defaultUser) : QString(),
        &usernameAccepted
    );

    if (!usernameAccepted || username.trimmed().isEmpty())
    {
        g_mount_operation_reply(operation, G_MOUNT_OPERATION_ABORTED);
        return;
    }

    bool passwordAccepted = false;

    QString password = QInputDialog::getText(
        authData->parent,
        "SMB Authentication - Password",
        "Enter your SMB password:",
        QLineEdit::Password,
        QString(),
        &passwordAccepted
    );

    if (!passwordAccepted)
    {
        g_mount_operation_reply(operation, G_MOUNT_OPERATION_ABORTED);
        return;
    }

    g_mount_operation_set_username(operation, username.toUtf8().constData());
    g_mount_operation_set_password(operation, password.toUtf8().constData());

    if (defaultDomain != nullptr)
    {
        g_mount_operation_set_domain(operation, defaultDomain);
    }

    g_mount_operation_set_password_save(operation, G_PASSWORD_SAVE_NEVER);
    g_mount_operation_reply(operation, G_MOUNT_OPERATION_HANDLED);
}

void onMountFinished(
    GObject* source, GAsyncResult* asyncResult, gpointer userData
)
{
    auto* result = static_cast<AsyncResult*>(userData);

    result->success =
        g_file_mount_enclosing_volume_finish(G_FILE(source), asyncResult, &result->error);

    g_main_loop_quit(result->loop);
}

void onUnmountFinished(
    GObject* source, GAsyncResult* asyncResult, gpointer userData
)
{
    auto* result = static_cast<AsyncResult*>(userData);

    result->success =
        g_mount_unmount_with_operation_finish(G_MOUNT(source), asyncResult, &result->error);

    g_main_loop_quit(result->loop);
}

} // namespace

NetworkSourceManager::NetworkSourceManager(
    QWidget* parent
)
    : parentWidget_(parent)
{
}

auto NetworkSourceManager::connectSMB(
    const QString& server,
    const QString& share,
    const QString& username,
    QString* mountPath,
    QString* errorMessage
) -> bool
{
#ifdef Q_OS_LINUX

    const QString serverAddress = server.trimmed();
    const QString shareName = share.trimmed();

    if (serverAddress.isEmpty() || shareName.isEmpty())
    {
        if (errorMessage != nullptr)
        {
            *errorMessage = "Server address and share name are required.";
        }
        return false;
    }

    if (serverAddress.contains('/') || shareName.contains('/'))
    {
        if (errorMessage != nullptr)
        {
            *errorMessage = "Invalid server address or share name.";
        }
        return false;
    }

    QString localMountPath = findSMBMountPath(serverAddress, shareName);

    if (!localMountPath.isEmpty())
    {
        if (isNetworkAvailable(localMountPath))
        {
            if (mountPath != nullptr)
            {
                *mountPath = localMountPath;
            }
            if (errorMessage != nullptr)
            {
                errorMessage->clear();
            }
            return true;
        }

        if (errorMessage != nullptr)
        {
            *errorMessage = "The SMB share is already mounted but is not accessible. "
                            "Disconnect it before reconnecting.";
        }
        return false;
    }

    const QString smbUrl = QString("smb://%1/%2").arg(serverAddress, shareName);

    const QByteArray urlBytes = smbUrl.toUtf8();

    GFile* file = g_file_new_for_uri(urlBytes.constData());

    GMountOperation* operation = g_mount_operation_new();

    AuthenticationData authData;
    authData.parent = parentWidget_;
    authData.username = username.trimmed();

    if (!authData.username.isEmpty())
    {
        const QByteArray usernameBytes = authData.username.toUtf8();

        g_mount_operation_set_username(operation, usernameBytes.constData());
    }

    g_signal_connect(operation, "ask-password", G_CALLBACK(onAskPassword), &authData);

    AsyncResult result;
    result.loop = g_main_loop_new(nullptr, FALSE);

    g_file_mount_enclosing_volume(
        file, G_MOUNT_MOUNT_NONE, operation, nullptr, onMountFinished, &result
    );

    g_main_loop_run(result.loop);
    g_main_loop_unref(result.loop);
    g_object_unref(operation);
    g_object_unref(file);

    if (!result.success)
    {
        if (errorMessage != nullptr)
        {
            *errorMessage = result.error ? QString::fromUtf8(result.error->message)
                                         : "Unable to mount the SMB share.";
        }

        if (result.error != nullptr)
        {
            g_error_free(result.error);
        }
        return false;
    }

    QElapsedTimer timer;
    timer.start();

    while (timer.elapsed() < 5000)
    {
        localMountPath = findSMBMountPath(serverAddress, shareName);

        if (!localMountPath.isEmpty())
        {
            break;
        }
        QThread::msleep(100);
    }

    if (localMountPath.isEmpty())
    {
        if (errorMessage != nullptr)
        {
            *errorMessage = "The SMB share was mounted, but its local path "
                            "could not be found.";
        }
        return false;
    }

    if (!isNetworkAvailable(localMountPath))
    {
        if (errorMessage != nullptr)
        {
            *errorMessage = "The SMB share was mounted but is not accessible.";
        }
        return false;
    }

    if (mountPath != nullptr)
    {
        *mountPath = localMountPath;
    }

    if (errorMessage != nullptr)
    {
        errorMessage->clear();
    }
    return true;

#else
    Q_UNUSED(server);
    Q_UNUSED(share);
    Q_UNUSED(username);
    Q_UNUSED(mountPath);

    if (errorMessage)
    {
        *errorMessage = "SMB is not implemented for this operating system.";
    }
    return false;
#endif
}

auto NetworkSourceManager::disconnectSMB(
    const QString& mountPath, QString* errorMessage
) -> bool
{
#ifdef Q_OS_LINUX

    if (mountPath.trimmed().isEmpty())
    {
        if (errorMessage != nullptr)
        {
            *errorMessage = "Invalid network path.";
        }
        return false;
    }

    GFile* file = g_file_new_for_path(mountPath.toUtf8().constData());
    GError* error = nullptr;
    GMount* mount = g_file_find_enclosing_mount(file, nullptr, &error);

    g_object_unref(file);

    if (mount == nullptr)
    {
        if (errorMessage != nullptr)
        {
            *errorMessage =
                error ? QString::fromUtf8(error->message) : "Unable to find the SMB mount.";
        }
        if (error != nullptr)
        {
            g_error_free(error);
        }
        return false;
    }

    AsyncResult result;
    result.loop = g_main_loop_new(nullptr, FALSE);

    g_mount_unmount_with_operation(
        mount, G_MOUNT_UNMOUNT_NONE, nullptr, nullptr, onUnmountFinished, &result
    );

    g_main_loop_run(result.loop);
    g_main_loop_unref(result.loop);
    g_object_unref(mount);

    if (!result.success)
    {
        if (errorMessage != nullptr)
        {
            *errorMessage = result.error ? QString::fromUtf8(result.error->message)
                                         : "Unable to disconnect the SMB share.";
        }

        if (result.error != nullptr)
        {
            g_error_free(result.error);
        }
        return false;
    }
    return true;

#else
    Q_UNUSED(mountPath);

    if (errorMessage)
    {
        *errorMessage = "SMB disconnection is not implemented for this operating system.";
    }
    return false;
#endif
}

auto NetworkSourceManager::isNetworkAvailable(
    const QString& mountPath
) const -> bool
{
#ifdef Q_OS_LINUX

    if (mountPath.trimmed().isEmpty())
    {
        return false;
    }

    const QFileInfo info(mountPath);

    return info.exists() && info.isDir() && info.isReadable() && QDir(mountPath).exists();

#else
    Q_UNUSED(mountPath);
    return false;

#endif
}
