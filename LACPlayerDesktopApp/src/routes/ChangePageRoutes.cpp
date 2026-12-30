#include <QJsonObject>
#include <QHttpServerRequest>

#include "WebServer.hpp"
#include "StackController.hpp"
#include "Enums.hpp"

QHttpServerResponse goHome(const QHttpServerRequest &request, const WebServer &webServer)
{
    QJsonObject json;

    if (webServer.isTokenValid(request))
    {
        json["code"] = HTTP_ACCEPTED;

        StackController::instance()->goToPage(CategoryIndex::Home);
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

        StackController::instance()->goToPage(CategoryIndex::Settings);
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

        // TODO: go to last stackview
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
