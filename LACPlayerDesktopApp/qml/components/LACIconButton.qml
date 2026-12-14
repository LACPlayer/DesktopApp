import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Button {
    id: control

    property string iconName: "play"
    property string hint: ""
    property bool primary: false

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

    ToolTip.visible: iconHover.hovered
    ToolTip.delay: 600
    ToolTip.text: hint

    background: Rectangle {
        radius: width / 2
        border.width: 0
        color: control.primary
               ? (control.down ? "#BBC3D6" : "#FFFFFF")
               : (control.down ? "#41485D"
                  : iconHover.hovered || control.visualFocus ? "#303648" : "transparent")
    }

    contentItem: Item {
        Canvas {
            id: glyph
            anchors.centerIn: parent
            width: control.primary ? 22 : 20
            height: width
            antialiasing: true
            readonly property color ink: control.primary ? "#191C27"
                : iconHover.hovered || control.visualFocus ? "#FFFFFF" : "#B5BCCE"
            readonly property string name: control.iconName
            onInkChanged: requestPaint()
            onNameChanged: requestPaint()
            onWidthChanged: requestPaint()
            onHeightChanged: requestPaint()

            onPaint: {
                const ctx = getContext("2d")
                ctx.clearRect(0, 0, width, height)
                ctx.save()
                ctx.scale(width / 24, height / 24)
                ctx.strokeStyle = ink
                ctx.fillStyle = ink
                ctx.lineWidth = 1.7
                ctx.lineCap = "round"
                ctx.lineJoin = "round"

                function line(x1, y1, x2, y2) {
                    ctx.moveTo(x1, y1)
                    ctx.lineTo(x2, y2)
                }
                function triangle(x1, y1, x2, y2, x3, y3) {
                    ctx.beginPath()
                    ctx.moveTo(x1, y1)
                    ctx.lineTo(x2, y2)
                    ctx.lineTo(x3, y3)
                    ctx.closePath()
                    ctx.fill()
                }

                switch (name) {
                case "play":
                    triangle(8, 5, 19, 12, 8, 19)
                    break
                case "previous":
                    triangle(18, 5, 7, 12, 18, 19)
                    ctx.fillRect(4, 5, 2, 14)
                    break
                case "next":
                    triangle(6, 5, 17, 12, 6, 19)
                    ctx.fillRect(18, 5, 2, 14)
                    break
                case "heart":
                    ctx.beginPath()
                    ctx.moveTo(12, 20)
                    ctx.bezierCurveTo(9, 17, 3, 13, 3, 8)
                    ctx.bezierCurveTo(3, 3, 9, 2, 12, 7)
                    ctx.bezierCurveTo(15, 2, 21, 3, 21, 8)
                    ctx.bezierCurveTo(21, 13, 15, 17, 12, 20)
                    ctx.closePath()
                    ctx.stroke()
                    break
                case "shuffle":
                    ctx.beginPath()
                    ctx.moveTo(3, 6)
                    ctx.lineTo(6, 6)
                    ctx.bezierCurveTo(11, 6, 13, 18, 18, 18)
                    ctx.lineTo(21, 18)
                    line(18, 15, 21, 18)
                    line(21, 18, 18, 21)
                    ctx.moveTo(3, 18)
                    ctx.lineTo(6, 18)
                    ctx.bezierCurveTo(8, 18, 9, 15, 10, 14)
                    ctx.moveTo(14, 10)
                    ctx.bezierCurveTo(16, 6, 17, 6, 18, 6)
                    ctx.lineTo(21, 6)
                    line(18, 3, 21, 6)
                    line(21, 6, 18, 9)
                    ctx.stroke()
                    break
                case "repeat":
                    ctx.beginPath()
                    ctx.moveTo(4, 10)
                    ctx.lineTo(4, 8)
                    ctx.quadraticCurveTo(4, 5, 7, 5)
                    ctx.lineTo(20, 5)
                    line(17, 2, 20, 5)
                    line(20, 5, 17, 8)
                    ctx.moveTo(20, 14)
                    ctx.lineTo(20, 16)
                    ctx.quadraticCurveTo(20, 19, 17, 19)
                    ctx.lineTo(4, 19)
                    line(7, 16, 4, 19)
                    line(4, 19, 7, 22)
                    ctx.stroke()
                    break
                case "playlist":
                    ctx.beginPath()
                    line(3, 5, 19, 5)
                    line(3, 10, 13, 10)
                    line(3, 15, 10, 15)
                    line(17, 12, 17, 22)
                    line(12, 17, 22, 17)
                    ctx.stroke()
                    break
                case "queue":
                    ctx.beginPath()
                    line(3, 5, 20, 5)
                    line(3, 10, 14, 10)
                    line(3, 15, 10, 15)
                    line(13, 18, 22, 18)
                    line(19, 15, 22, 18)
                    line(22, 18, 19, 21)
                    ctx.stroke()
                    break
                case "volume":
                    ctx.beginPath()
                    ctx.moveTo(3, 9)
                    ctx.lineTo(7, 9)
                    ctx.lineTo(12, 5)
                    ctx.lineTo(12, 19)
                    ctx.lineTo(7, 15)
                    ctx.lineTo(3, 15)
                    ctx.closePath()
                    ctx.stroke()
                    ctx.beginPath()
                    ctx.arc(12, 12, 5, -0.75, 0.75)
                    ctx.stroke()
                    ctx.beginPath()
                    ctx.arc(12, 12, 9, -0.75, 0.75)
                    ctx.stroke()
                    break
                case "more":
                    for (let x = 5; x <= 19; x += 7) {
                        ctx.beginPath()
                        ctx.arc(x, 12, 1.5, 0, Math.PI * 2)
                        ctx.fill()
                    }
                    break
                case "music":
                    ctx.beginPath()
                    line(9, 17, 9, 6)
                    line(9, 6, 19, 4)
                    line(19, 4, 19, 15)
                    ctx.stroke()
                    ctx.beginPath()
                    ctx.arc(6, 17, 3, 0, Math.PI * 2)
                    ctx.fill()
                    ctx.beginPath()
                    ctx.arc(16, 15, 3, 0, Math.PI * 2)
                    ctx.fill()
                    break
                }
                ctx.restore()
            }
        }
    }
}
