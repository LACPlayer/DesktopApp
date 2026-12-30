#ifndef MEDIAQUEUE_HPP
#define MEDIAQUEUE_HPP

#include <QHttpServerResponse>
#include <QHttpServerRequest>
#include <WebServer.hpp>

QHttpServerResponse addMediaToQueue(const QHttpServerRequest &request, const WebServer &webServer);
QHttpServerResponse removeMediaFromQueue(const QHttpServerRequest &request, const WebServer &webServer);

#endif
