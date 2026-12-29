#ifndef CHANGEPAGEROUTES_HPP
#define CHANGEPAGEROUTES_HPP

#include <QHttpServerResponse>
#include <QHttpServerRequest>
#include <WebServer.hpp>

QHttpServerResponse goHome(const QHttpServerRequest &request, const WebServer &webServer);
QHttpServerResponse goSettings(const QHttpServerRequest &request, const WebServer &webServer);
QHttpServerResponse goBack(const QHttpServerRequest &request, const WebServer &webServer);
QHttpServerResponse goValidate(const QHttpServerRequest &request, const WebServer &webServer);

#endif
