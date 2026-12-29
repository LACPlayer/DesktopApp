#ifndef SOUNDCONTROL_HPP
#define SOUNDCONTROL_HPP

#include <QHttpServerResponse>
#include <QHttpServerRequest>
#include <WebServer.hpp>

QHttpServerResponse muteSound(const QHttpServerRequest &request, const WebServer &webServer);
QHttpServerResponse unmuteSound(const QHttpServerRequest &request, const WebServer &webServer);
QHttpServerResponse increaseVolume(const QHttpServerRequest &request, const WebServer &webServer);
QHttpServerResponse decreaseVolume(const QHttpServerRequest &request, const WebServer &webServer);

#endif
