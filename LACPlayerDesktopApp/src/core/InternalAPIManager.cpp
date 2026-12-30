#include <QTcpServer>
#include <QHttpServer>
#include <QHostAddress>
#include <qtypes.h>

#include "WebServer.hpp"
#include "ChangePageRoutes.hpp"
#include "ChooseTrack.hpp"
#include "MediaControl.hpp"
#include "MediaQueue.hpp"
#include "SoundControl.hpp"

void createAPIRoutes(QHttpServer &server, WebServer &webServer, QTcpServer &tcp)
{
    server.route("/goHome", [&](const QHttpServerRequest &request) { return goHome(request, webServer); });
    server.route("/goSettings", [&](const QHttpServerRequest &request) { return goSettings(request, webServer); });
    server.route("/goBack", [&](const QHttpServerRequest &request) { return goBack(request, webServer); });
    server.route("/goValidate", [&](const QHttpServerRequest &request) { return goValidate(request, webServer); });

    server.route("/moveArrowLeft", [&](const QHttpServerRequest &request) { return moveArrowLeft(request, webServer); });
    server.route("/moveArrowRight", [&](const QHttpServerRequest &request) { return moveArrowRight(request, webServer); });
    server.route("/moveArrowUp", [&](const QHttpServerRequest &request) { return moveArrowUp(request, webServer); });
    server.route("/moveArrowDown", [&](const QHttpServerRequest &request) { return moveArrowDown(request, webServer); });
    server.route("/playMedia", [&](const QHttpServerRequest &request) { return playMedia(request, webServer); });
    server.route("/pauseMedia", [&](const QHttpServerRequest &request) { return pauseMedia(request, webServer); });
    server.route("/stopMedia", [&](const QHttpServerRequest &request) { return stopMedia(request, webServer); });
    server.route("/goBackwardsMedia", [&](const QHttpServerRequest &request) { return goBackwardsMedia(request, webServer); });
    server.route("/goForwardsMedia", [&](const QHttpServerRequest &request) { return goForwardsMedia(request, webServer); });

    server.route("/muteSound", [&](const QHttpServerRequest &request) { return muteSound(request, webServer); });
    server.route("/unmuteSound", [&](const QHttpServerRequest &request) { return unmuteSound(request, webServer); });
    server.route("/increaseVolume", [&](const QHttpServerRequest &request) { return increaseVolume(request, webServer); });
    server.route("/decreaseVolume", [&](const QHttpServerRequest &request) { return decreaseVolume(request, webServer); });

    server.route("/chooseSubtitleTrack/<arg>", [&](qint32 trackIndex, const QHttpServerRequest &request) { return chooseSubtitleTrack(trackIndex, request, webServer); });
    server.route("/chooseAudioTrack/<arg>", [&](qint32 trackIndex, const QHttpServerRequest &request) { return chooseAudioTrack(trackIndex, request, webServer); });

    server.route("/addMediaToQueue", [&](const QHttpServerRequest &request) { return addMediaToQueue(request, webServer); });
    server.route("/removeMediaFromQueue", [&](const QHttpServerRequest &request) { return removeMediaFromQueue(request, webServer); });

    server.route("/generateInvitationToken", [&]() { return webServer.generateInvitationToken(); });
    server.route("/addDevice", [&](const QHttpServerRequest &request) { return webServer.addDevice(request); });
    server.route("/removeDevice", [&](const QHttpServerRequest &request) { return webServer.removeDevice(request); });

    tcp.listen(QHostAddress::Any, 8080);
    server.bind(&tcp);
}
