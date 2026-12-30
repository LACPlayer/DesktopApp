#ifndef MEDIACONTROL_HPP
#define MEDIACONTROL_HPP

#include <QHttpServerResponse>
#include <QHttpServerRequest>
#include <WebServer.hpp>

QHttpServerResponse moveArrowLeft(const QHttpServerRequest &request, const WebServer &webServer);
QHttpServerResponse moveArrowRight(const QHttpServerRequest &request, const WebServer &webServer);
QHttpServerResponse moveArrowUp(const QHttpServerRequest &request, const WebServer &webServer);
QHttpServerResponse moveArrowDown(const QHttpServerRequest &request, const WebServer &webServer);
QHttpServerResponse playMedia(const QHttpServerRequest &request, const WebServer &webServer);
QHttpServerResponse pauseMedia(const QHttpServerRequest &request, const WebServer &webServer);
QHttpServerResponse stopMedia(const QHttpServerRequest &request, const WebServer &webServer);
QHttpServerResponse goBackwardsMedia(const QHttpServerRequest &request, const WebServer &webServer);
QHttpServerResponse goForwardsMedia(const QHttpServerRequest &request, const WebServer &webServer);

#endif
