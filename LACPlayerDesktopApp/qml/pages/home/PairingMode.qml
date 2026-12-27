import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Item {
    function openAddRemoteDialog()
    {
        addRemoteDialog.open()
    }

    function getCurrentCountdown()
    {
        /*const int remaining = pairingManager_.remainingSeconds();

        if (remaining <= 0) {
            codeLabel_->setText("------");
            countdownLabel_->setText("Code expired");
            statusLabel_->setText(
                "Generate a new code to try again."
            );

            regenerateButton_->setVisible(true);
            return;
        }

        const int minutes = remaining / 60;
        const int seconds = remaining % 60;

        QString("Expires in %1:%2")
            .arg(minutes)
            .arg(seconds, 2, 10, QChar('0'))*/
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

        interval: 120000
        repeat: false
        running: false

        onTriggered: {
            console.log("TIMER IS DONE")
        }
    }

    Dialog {
        id: addRemoteDialog

        onAboutToShow: pairingTimer.restart()
        onClosed: pairingTimer.stop()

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

            Label {
                Layout.fillWidth: true
                text: "aaa"
                color: "#FFFFFF"

                background: Rectangle {
                    color: "#2b2d42"
                    border.width: 1
                    border.color: "#353B4F"
                    radius: 12
                }

                font.pixelSize: 34
                font.weight: 700
                font.letterSpacing: 8
                padding: 18
                horizontalAlignment: Text.AlignHCenter
                verticalAlignment: Text.AlignVCenter
            }

            Label {
                Layout.fillWidth: true
                text: "Expires in ..."
                font.pixelSize: 13
                color: "#C7C9D3"
                horizontalAlignment: Text.AlignHCenter
                verticalAlignment: Text.AlignVCenter
            }

            Label {
                Layout.fillWidth: true
                text: "Waiting for your mobile device..."
                font.pixelSize: 12
                color: "#C7C9D3"
                horizontalAlignment: Text.AlignHCenter
                verticalAlignment: Text.AlignVCenter
                wrapMode: Text.WordWrap
            }

            ButtonTemplate {
                text: "Generate a new code"
                visible: true
            }

            ButtonTemplate {
                text: "Close"
                onClicked: addRemoteDialog.reject()
            }
        }
    }
}
