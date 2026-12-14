import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

ColumnLayout {
    id: homePageContentContentColumn

    spacing: 24

    RowLayout {
        spacing: 4

        Label {
            text: "Hello User" // TODO: connect this to display user name
            font.pixelSize: 28
            font.weight: 700
            color: "#FFFFFF"
            background: Rectangle {
                color: "transparent"
            }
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
                console.log("Add a remote...")  // TODO: connect this to appropriate signal
            }
        }
    }

    // TODO: add now playing module

    RowLayout {
        Label {
            text: "Progress"
            font.pixelSize: 18
            font.weight: 600
            color: "#FFFFFF"
            background: Rectangle {
                color: "transparent"
            }
        }

        Item {
            Layout.fillWidth: true
        }

        Button {
            id: viewAllActivityBtn

            background: Rectangle {
                color: "transparent"
                border.width: 0
            }

            contentItem: Text {
                text: "View all activity"
                color: viewAllActivityBtn.hovered ? "#C7C9D3" : "#757E93"
                font.pixelSize: 12
            }

            HoverHandler {
                cursorShape: Qt.PointingHandCursor
            }

            onClicked: {
                console.log("display all activity...") // TODO: connect this to appropriate signal
            }
        }
    }

    Item {
        Layout.fillWidth: true
    }
}
