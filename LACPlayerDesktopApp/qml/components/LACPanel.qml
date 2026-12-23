import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Rectangle {
    id: panel

    property string title: ""
    property bool actionVisible: false
    property string actionText: "+"
    property string actionHint: ""

    default property alias panelContent: contentArea.data

    signal closeRequested()
    signal actionRequested()

    color: "#25283A"
    radius: 12
    border.color: "#353B4F"
    clip: true

    Keys.onEscapePressed: panel.closeRequested()

    data: [
        ColumnLayout {
            anchors.fill: parent
            anchors.margins: 16
            spacing: 16

            RowLayout {
                Layout.fillWidth: true
                spacing: 8

                Label {
                    Layout.fillWidth: true

                    text: panel.title
                    color: "#FFFFFF"
                    font.family: "Arial"
                    font.pixelSize: 18
                    font.bold: true
                    elide: Text.ElideRight
                }

                LACActionButton {
                    implicitWidth: 30
                    implicitHeight: 30

                    text: "×"
                    Accessible.name: "Close panel"
                    onClicked: panel.closeRequested()
                }

                LACActionButton {
                    implicitWidth: 30
                    implicitHeight: 30

                    visible: panel.actionVisible
                    text: panel.actionText
                    Accessible.name: panel.actionHint
                    onClicked: panel.actionRequested()
                }
            }

            Item {
                id: contentArea

                Layout.fillWidth: true
                Layout.fillHeight: true
                clip: true
            }
        }
    ]
}