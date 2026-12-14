import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Button {
    id: control

    property url iconSource: ""
    property string hint: ""
    property bool primary: false
    property int iconSize: primary ? 22 : 20

    implicitWidth: primary ? 40 : 30
    implicitHeight: primary ? 40 : 30

    Layout.preferredWidth: implicitWidth
    Layout.minimumWidth: implicitWidth
    Layout.maximumWidth: implicitWidth

    Layout.preferredHeight: implicitHeight
    Layout.minimumHeight: implicitHeight
    Layout.maximumHeight: implicitHeight

    padding: 0
    hoverEnabled: true
    Accessible.name: hint

    HoverHandler {
        id: iconHover
        cursorShape: Qt.PointingHandCursor
    }

    ToolTip.visible: iconHover.hovered && control.hint.length > 0
    ToolTip.delay: 600
    ToolTip.text: hint

    background: Rectangle {
        radius: width / 2
        border.width: 0

        color: control.primary
               ? (control.down ? "#BBC3D6"
                  : iconHover.hovered ? "#E3E7EF" : "#FFFFFF")
               : (control.down ? "#41485D"
                  : iconHover.hovered || control.visualFocus
                    ? "#303648" : "transparent")
    }

    contentItem: Item {
        Image {
            anchors.centerIn: parent
            width: control.iconSize
            height: control.iconSize

            source: control.iconSource
            fillMode: Image.PreserveAspectFit
            smooth: true
            opacity: control.enabled ? 1 : 0.4
        }
    }
}