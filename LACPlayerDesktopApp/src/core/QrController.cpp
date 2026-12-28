#include <QNetworkRequest>
#include <QNetworkReply>
#include <QJsonDocument>
#include <QJsonObject>

#include "QrController.hpp"
#include "qrcodegen.hpp"

QrController::QrController(QObject *parent)
: QQuickImageProvider(QQuickImageProvider::Image), _qrData("")
{}

QrController* QrController::instance()
{
    static QrController* inst = new QrController();
    return inst;
}

QrController* QrController::create(QQmlEngine* qmlEngine, QJSEngine* jsEngine)
{
    Q_UNUSED(qmlEngine)
    Q_UNUSED(jsEngine)
    
    QrController* inst = instance();
    QQmlEngine::setObjectOwnership(inst, QQmlEngine::CppOwnership);
    return inst;
}

QString QrController::fetchQrContent()
{
    QUrl url("http://localhost:8080/generateInvitationToken");
    QNetworkRequest request(url);

    QNetworkReply *reply = _networkManager.get(request);

    connect(reply, &QNetworkReply::finished, this, [this, reply]()
    {
        reply->deleteLater();

        if (reply->error() != QNetworkReply::NoError)
        {
            qWarning() << "Network error: " << reply->errorString();
            return;
        }

        QByteArray responseData = reply->readAll();
        QJsonDocument jsonDoc = QJsonDocument::fromJson(responseData);

        if (jsonDoc.isObject())
        {
            QJsonObject jsonObj = jsonDoc.object();
            
            QString token = jsonObj["invitToken"].toString();
            qDebug() << "Token is:" << token;

            setQrData(token);
        }
    });
    
    return "";
}

QString QrController::qrData() const
{
    return _qrData;
}

void QrController::setQrData(const QString &data)
{
    if (_qrData != data) {
        _qrData = data;
        emit qrDataChanged();
    }
}

QImage QrController::requestImage(const QString &id, QSize *size, const QSize &requestedSize)
{
    Q_UNUSED(id)

    if (_qrData.isEmpty())
        return QImage();

    const qrcodegen::QrCode qr = qrcodegen::QrCode::encodeText(_qrData.toUtf8().constData(), qrcodegen::QrCode::Ecc::MEDIUM);
    int qrSize = qr.getSize();
    int border = 2;
    int totalSize = qrSize + border * 2;

    QImage image(totalSize, totalSize, QImage::Format_RGB32);
    image.fill(Qt::white);

    for (int y = 0; y < qrSize; y++) {
        for (int x = 0; x < qrSize; x++) {
            if (qr.getModule(x, y)) {
                image.setPixelColor(x + border, y + border, Qt::black);
            }
        }
    }

    int finalW = requestedSize.width() > 0 ? requestedSize.width() : 250;
    int finalH = requestedSize.height() > 0 ? requestedSize.height() : 250;
    if (size)
        *size = QSize(finalW, finalH);

    return image.scaled(finalW, finalH, Qt::KeepAspectRatio, Qt::FastTransformation);
}
