#include <QJsonObject>
#include <QHttpServerRequest>

#include "WebServer.hpp"

QHttpServerResponse goHome(const QHttpServerRequest &request, const WebServer &webServer)
{
    QJsonObject json;

    if (webServer.isTokenValid(request))
    {
        json["code"] = HTTP_ACCEPTED;

        // TODO: set QML category to Home
    }
    else
    {
        json["code"] = HTTP_REFUSED;
    }

    return QHttpServerResponse(json);
}

QHttpServerResponse goSettings(const QHttpServerRequest &request, const WebServer &webServer)
{
    QJsonObject json;

    if (webServer.isTokenValid(request))
    {
        json["code"] = HTTP_ACCEPTED;
    }
    else
    {
        json["code"] = HTTP_REFUSED;
    }

    json["code"] = HTTP_REFUSED;

    return QHttpServerResponse(json);
}

QHttpServerResponse goBack(const QHttpServerRequest &request, const WebServer &webServer)
{
    QJsonObject json;

    if (webServer.isTokenValid(request))
    {
        json["code"] = HTTP_ACCEPTED;
    }
    else
    {
        json["code"] = HTTP_REFUSED;
    }

    return QHttpServerResponse(json);
}

QHttpServerResponse goValidate(const QHttpServerRequest &request, const WebServer &webServer)
{
    QJsonObject json;

    if (webServer.isTokenValid(request))
    {
        json["code"] = HTTP_ACCEPTED;
    }
    else
    {
        json["code"] = HTTP_REFUSED;
    }

    return QHttpServerResponse(json);
}
