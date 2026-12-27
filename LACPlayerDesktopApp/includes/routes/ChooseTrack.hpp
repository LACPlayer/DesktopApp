#ifndef CHOOSETRACK_HPP
#define CHOOSETRACK_HPP

#include <QHttpServerResponse>
#include <QHttpServerRequest>
#include <WebServer.hpp>

QHttpServerResponse chooseSubtitleTrack(qint32 trackIndex, const QHttpServerRequest &request, const WebServer &webServer);
QHttpServerResponse chooseAudioTrack(qint32 trackIndex, const QHttpServerRequest &request, const WebServer &webServer);

#endif
