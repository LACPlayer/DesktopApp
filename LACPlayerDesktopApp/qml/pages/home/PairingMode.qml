import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Item {
    function openAddRemoteDialog()
    {
        addRemoteDialog.open()
    }

    component ButtonTemplate : Button {
        id: btnRoot
        Layout.fillWidth: true

        topPadding: 10
        bottomPadding: 10
        leftPadding: 18
        rightPadding: 18

        background: Rectangle {
            color: !btnRoot.enabled ? "#353B4F" : (btnRoot.hovered ? "#898ea7" : "#757E93")
            border.width: 0
            radius: 8
        }

        contentItem: Text {
            text: btnRoot.text
            color: !btnRoot.enabled ? "#898ea7" : "#FFFFFF"
            font.weight: 600
            horizontalAlignment: Text.AlignHCenter
            verticalAlignment: Text.AlignVCenter
        }
    }

    Timer {
        id: pairingTimer

        property int remainingSeconds: 120
        property bool hasOpened: false

        interval: 1000
        repeat: true
        running: false

        function resetAndStart() {
            remainingSeconds = 120
            restart()
        }

        onTriggered: {
            if (remainingSeconds > 0)
            {
                remainingSeconds--
            }
            else
            {
                stop()
            }
        }
    }

    Dialog {
        id: addRemoteDialog

        onAboutToShow: {
            if (!pairingTimer.hasOpened)
            {
                pairingTimer.hasOpened = true
                pairingTimer.resetAndStart()
                QrController.fetchQrContent()
            }
        }

        modal: true
        anchors.centerIn: Overlay.overlay
        padding: 0
        width: 400

        leftPadding: 28
        topPadding: 24
        rightPadding: 28
        bottomPadding: 24

        Overlay.modal: Rectangle {
            color: '#96000000'
        }

        background: Rectangle {
            color: "#1D202C"
            border.color: "#353B4F"
            border.width: 1
            radius: 14
        }

        contentItem: ColumnLayout {
            spacing: 16

            Label {
                Layout.fillWidth: true
                text: "Connect your mobile device"
                color: "#FFFFFF"
                background: null
                horizontalAlignment: Text.AlignHCenter
                verticalAlignment: Text.AlignVCenter
                font.pixelSize: 18
                font.weight: 700
            }

            Label {
                Layout.fillWidth: true
                text: "Scan this QR code on your mobile application"
                color: "#C7C9D3"
                background: null
                horizontalAlignment: Text.AlignHCenter
                verticalAlignment: Text.AlignVCenter
                wrapMode: Text.WordWrap
                font.pixelSize: 12
            }

            Image {
                Layout.preferredWidth: 200
                Layout.preferredHeight: 200
                Layout.alignment: Qt.AlignHCenter
                Layout.topMargin: 12
                Layout.bottomMargin: 12

                visible: QrController.qrData !== ""
                source: QrController.qrData !== ""
                        ? "image://qrcode/" + encodeURIComponent(QrController.qrData) 
                        : ""
                sourceSize: Qt.size(200, 200)
                smooth: false
            }

            Label {
                Layout.fillWidth: true
                font.pixelSize: 13
                color: pairingTimer.remainingSeconds > 0 ? "#C7C9D3" : "#FF5555"
                horizontalAlignment: Text.AlignHCenter
                verticalAlignment: Text.AlignVCenter

                text: {
                    if (pairingTimer.remainingSeconds <= 0)
                        return "Code expired"

                    let minutes = Math.floor(pairingTimer.remainingSeconds / 60)
                    let seconds = pairingTimer.remainingSeconds % 60
                    return "Expires in " + minutes + ":" + seconds.toString().padStart(2, '0')
                }
            }

            Label {
                Layout.fillWidth: true
                text: "Waiting for your mobile device"
                font.pixelSize: 12
                color: "#C7C9D3"
                horizontalAlignment: Text.AlignHCenter
                verticalAlignment: Text.AlignVCenter
                wrapMode: Text.WordWrap
            }

            ButtonTemplate {
                text: "Generate a new code"
                visible: true
                enabled: pairingTimer.remainingSeconds === 0
                onClicked: {
                    pairingTimer.resetAndStart()
                    QrController.fetchQrContent()
                }
            }

            ButtonTemplate {
                text: "Close"
                onClicked: addRemoteDialog.reject()
            }
        }
    }
}
