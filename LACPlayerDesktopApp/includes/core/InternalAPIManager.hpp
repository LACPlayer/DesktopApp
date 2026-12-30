#ifndef INTERNALAPIMANAGER_HPP
#define INTERNALAPIMANAGER_HPP

#include <QTcpServer>
#include <QHttpServer>
#include <WebServer.hpp>

void createAPIRoutes(QHttpServer &server, WebServer &webServer, QTcpServer &tcp);

#endif
