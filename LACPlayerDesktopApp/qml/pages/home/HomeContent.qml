import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import LACPlayerModule

ColumnLayout {
    id: homePageContentColumn

    spacing: 24

    PairingMode {
        id: pairingMode
    }

    RowLayout {
        spacing: 4

        Label {
            text: "Hello " + Globals.username
            font.pixelSize: 28
            font.weight: 700
            color: "#FFFFFF"
            background: null
        }

        Item {
            Layout.fillWidth: true
        }

        Button {
            id: joinRemoteBtn

            Layout.preferredWidth: 150
            Layout.preferredHeight: 38

            background: Rectangle {
                color: joinRemoteBtn.pressed ? "#616777" : (joinRemoteBtn.hovered ? "#898ea7" : "#757E93")
                border.width: 0
                radius: 10
            }
            
            contentItem: Text {
                text: "Add Remote"
                color: "#FFFFFF"
                font.pixelSize: 13
                font.weight: 700
                horizontalAlignment: Text.AlignHCenter
                verticalAlignment: Text.AlignVCenter
            }

            onClicked: {
                pairingMode.openAddRemoteDialog()
            }
        }
    }

    Rectangle {
        Layout.fillWidth: true
        Layout.preferredHeight: 175
        color: "#2b2d42"
        border.width: 1
        border.color: "#353B4F"
        radius: 14

        RowLayout {
            anchors.fill: parent
            anchors.leftMargin: 24
            anchors.topMargin: 20
            anchors.rightMargin: 24
            anchors.bottomMargin: 20
            Layout.fillWidth: true
            spacing: 20

            Button {
                id: nowPlayingPlayingBtn

                Layout.preferredWidth: 46
                Layout.preferredHeight: 46
                leftPadding: 2
                
                background: Rectangle {
                    color: nowPlayingPlayingBtn.hovered ? "#FFFFFF" : (nowPlayingPlayingBtn.pressed ? "#757E93" : "#C7C9D3")
                    border.width: 0
                    radius: 23
                }

                contentItem: Text {
                    text: "▶"
                    color: "#1D202C"
                    font.pixelSize: 15
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                }

                HoverHandler {
                    cursorShape: Qt.PointingHandCursor
                }

                onClicked: {
                    console.log("Play 'now playing'")
                }
            }

            ColumnLayout {
                Layout.fillWidth: true
                spacing: 4

                Label {
                    Layout.fillWidth: true
                    text: "CONTINUE WATCHING"
                    font.pixelSize: 10
                    font.weight: 700
                    font.letterSpacing: 1
                    color: "#C7C9D3"
                    background: null
                }

                Label {
                    Layout.fillWidth: true
                    text: "Now Playing"
                    font.pixelSize: 24
                    font.weight: 700
                    color: "#FFFFFF"
                    background: null
                }

                Label {
                    Layout.fillWidth: true
                    text: "Blackpink - Jump (뛰어) · 3 min remaining"
                    font.pixelSize: 12
                    color: "#C7C9D3"
                    background: null
                }
            }

            Label {
                Layout.preferredWidth: 260
                Layout.preferredHeight: 125
                text: "BANNER PREVIEW"

                background: Rectangle {
                    color: "#353B4F"
                    radius: 10
                }

                font.pixelSize: 11
                color: "#C7C9D3"
                horizontalAlignment: Text.AlignHCenter
                verticalAlignment: Text.AlignVCenter
            }
        }
    }

    RowLayout {
        Label {
            text: "Progress"
            font.pixelSize: 18
            font.weight: 600
            color: "#FFFFFF"
            background: null
        }

        Item {
            Layout.fillWidth: true
        }

        Button {
            id: viewAllActivityBtn

            background: null

            contentItem: Text {
                text: "View all activity"
                color: viewAllActivityBtn.hovered ? "#C7C9D3" : "#757E93"
                font.pixelSize: 12
            }

            HoverHandler {
                cursorShape: Qt.PointingHandCursor
            }

            onClicked: {
                console.log("Display all activity...") // TODO: connect this to appropriate signal
            }
        }
    }

    Item {
        Layout.fillHeight: true
    }
}
