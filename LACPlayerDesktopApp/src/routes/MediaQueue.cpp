#include <QJsonObject>
#include "WebServer.hpp"

#include <QHttpServerRequest>

QHttpServerResponse addMediaToQueue(const QHttpServerRequest &request, const WebServer &webServer)
{ // TODO: what parameter type to send media info?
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

QHttpServerResponse removeMediaFromQueue(const QHttpServerRequest &request, const WebServer &webServer)
{ // TODO: what parameter type to send media info?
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
