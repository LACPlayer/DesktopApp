import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../../components"

Rectangle {
    id: bar

    property string trackTitle: "No track selected"
    property string trackArtist: "Select a track"
    property url coverSource: ""
    property string elapsedText: "0:00"
    property string durationText: "0:00"

    implicitHeight: 112
    color: "#191C27"

    Rectangle {
        anchors.top: parent.top
        width: parent.width
        height: 1
        color: "#353B4F"
    }

    RowLayout {
        anchors.left: parent.left
        anchors.leftMargin: 18
        anchors.verticalCenter: parent.verticalCenter
        width: Math.max(0, Math.min(280, (bar.width - centerPanel.width) / 2 - 36))
        spacing: 10

        Rectangle {
            Layout.preferredWidth: 48
            Layout.preferredHeight: 48
            radius: 6
            color: "#2B3042"
            clip: true

            Image {
                id: cover
                anchors.fill: parent
                source: bar.coverSource
                sourceSize.width: 128
                sourceSize.height: 128
                asynchronous: true
                fillMode: Image.PreserveAspectCrop
                visible: status === Image.Ready
            }
            LACIconButton {
                anchors.centerIn: parent
                iconSource: "qrc:/assets/icons/music.png"
                enabled: false
                visible: cover.status !== Image.Ready
                Accessible.ignored: true
            }
        }

        ColumnLayout {
            Layout.fillWidth: true
            Layout.minimumWidth: 30
            spacing: 5
            Text {
                Layout.fillWidth: true
                text: bar.trackTitle
                color: "#FFFFFF"
                font.family: "Arial"
                font.pixelSize: 13
                font.bold: true
                elide: Text.ElideRight
            }
            Text {
                Layout.fillWidth: true
                text: bar.trackArtist
                color: "#9FA8BD"
                font.family: "Arial"
                font.pixelSize: 11
                elide: Text.ElideRight
            }
        }

    }

    ColumnLayout {
        id: centerPanel
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.verticalCenter: parent.verticalCenter
        width: Math.min(560, Math.max(304, bar.width * 0.46))
        spacing: 10

        RowLayout {
            Layout.alignment: Qt.AlignHCenter
            Layout.fillWidth: false
            spacing: centerPanel.width >= 380 ? 24 : 14
            LACIconButton { iconSource: "qrc:/assets/icons/heart.png"; hint: "Add to favorites"}
            LACIconButton { iconSource: "qrc:/assets/icons/shuffle.png"; hint: "Shuffle" }
            LACIconButton { iconSource: "qrc:/assets/icons/previousTrack.png"; hint: "Previous track" }
            LACIconButton { iconSource: "qrc:/assets/icons/play.png"; hint: "Play"; primary: true }
            LACIconButton { iconSource: "qrc:/assets/icons/nextTrack.png"; hint: "Next track" }
            LACIconButton { iconSource: "qrc:/assets/icons/repeat.png"; hint: "Repeat" }
            Item {
                Layout.preferredWidth: 30
                Layout.minimumWidth: 30
                Layout.maximumWidth: 30
                Layout.preferredHeight: 30
            }
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: 6
            Text {
                Layout.preferredWidth: 42
                Layout.minimumWidth: 42
                Layout.maximumWidth: 42
                horizontalAlignment: Text.AlignHCenter
                text: bar.elapsedText
                color: "#9FA8BD"
                font.family: "Arial"
                font.pixelSize: 10
            }
            LACSlider {
                Layout.fillWidth: true
                value: 0
                Accessible.name: "Playback position"
            }
            Text {
                Layout.preferredWidth: 42
                Layout.minimumWidth: 42
                Layout.maximumWidth: 42
                horizontalAlignment: Text.AlignHCenter
                text: bar.durationText
                color: "#9FA8BD"
                font.family: "Arial"
                font.pixelSize: 10
            }
        }
    }

    ColumnLayout {
        anchors.right: parent.right
        anchors.rightMargin: 18
        anchors.verticalCenter: parent.verticalCenter
        width: Math.max(0, Math.min(180, (bar.width - centerPanel.width) / 2 - 36))
        spacing: 8

        RowLayout {
            Layout.alignment: Qt.AlignRight
            Layout.fillWidth: false
            spacing: 9
            LACIconButton { iconSource: "qrc:/assets/icons/addToPlaylist.png"; hint: "Add to playlist" }
            LACIconButton { iconSource: "qrc:/assets/icons/addToQueue.png"; hint: "Add to queue" }
            LACIconButton { iconSource: "qrc:/assets/icons/more.png"; hint: "More options" }
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: 4
            LACIconButton { iconSource: "qrc:/assets/icons/volumeOn.png"; hint: "Mute" }
            LACSlider {
                id: volume
                Layout.fillWidth: true
                value: 70
                Accessible.name: "Volume"
                ToolTip.visible: hovered || pressed
                ToolTip.text: Math.round(value) + "%"
            }
        }
    }
}
