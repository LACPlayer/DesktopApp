#include <QJsonObject>
#include "WebServer.hpp"

#include <QHttpServerRequest>

QHttpServerResponse muteSound(const QHttpServerRequest &request, const WebServer &webServer)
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

QHttpServerResponse unmuteSound(const QHttpServerRequest &request, const WebServer &webServer)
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

QHttpServerResponse increaseVolume(const QHttpServerRequest &request, const WebServer &webServer)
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

QHttpServerResponse decreaseVolume(const QHttpServerRequest &request, const WebServer &webServer)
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
