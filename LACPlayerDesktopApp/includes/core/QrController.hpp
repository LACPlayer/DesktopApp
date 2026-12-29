#ifndef QRCONTROLLER_HPP
#define QRCONTROLLER_HPP

#include <QQuickImageProvider>
#include <QQmlEngine>
#include <QNetworkAccessManager>

class QrController : public QQuickImageProvider {
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    Q_PROPERTY(QString qrData READ qrData NOTIFY qrDataChanged)

public:
    static QrController* instance();
    static QrController* create(QQmlEngine *qmlEngine, QJSEngine *jsEngine);
    QString qrData() const;
    void setQrData(const QString &data);
    QImage requestImage(const QString &id, QSize *size, const QSize &requestedSize) override;
    Q_INVOKABLE QString fetchQrContent();

signals:
    void qrDataChanged();

private:
    explicit QrController(QObject *parent = nullptr);
    QString _qrData;
    QNetworkAccessManager _networkManager;
};

#endif
