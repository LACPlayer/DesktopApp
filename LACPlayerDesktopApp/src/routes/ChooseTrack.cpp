#include <QJsonObject>
#include "WebServer.hpp"

#include <QHttpServerRequest>

QHttpServerResponse chooseSubtitleTrack(qint32 trackIndex, const QHttpServerRequest &request, const WebServer &webServer)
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

QHttpServerResponse chooseAudioTrack(qint32 trackIndex, const QHttpServerRequest &request, const WebServer &webServer)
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
