import QtQuick
import QtQuick.Controls

Button {
    id: control
    implicitWidth: 130
    implicitHeight: 38
    padding: 10
    hoverEnabled: true
    Accessible.name: text

    HoverHandler {
        id: hover
        cursorShape: Qt.PointingHandCursor
    }

    background: Rectangle {
        radius: 10
        border.width: 0
        opacity: control.enabled ? 1 : 0.7
        color: control.down || control.checked ? "#616777"
               : hover.hovered ? "#898EA7" : "#757E93"
    }

    contentItem: Text {
        text: control.text
        color: "#FFFFFF"
        font.family: "Arial"
        font.pixelSize: 12
        font.weight: Font.Bold
        renderType: Text.NativeRendering
        horizontalAlignment: Text.AlignHCenter
        verticalAlignment: Text.AlignVCenter
        elide: Text.ElideRight
        opacity: control.enabled ? 1 : 0.7
    }
}
