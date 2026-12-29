import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Slider {
    id: slider

    from: 0
    to: 100
    stepSize: 1
    implicitHeight: 22
    hoverEnabled: true

    HoverHandler {
        id: sliderHover
        cursorShape: Qt.PointingHandCursor
    }

    background: Rectangle {
        x: slider.leftPadding
        y: slider.topPadding + slider.availableHeight / 2 - height / 2
        width: slider.availableWidth
        height: 4
        radius: 2
        color: "#414656"

        Rectangle {
            width: slider.visualPosition * parent.width
            height: parent.height
            radius: 2
            color: sliderHover.hovered || slider.pressed ? "#C2CEFF" : "#B5BCCE"
        }
    }

    handle: Rectangle {
        x: slider.leftPadding + slider.visualPosition * (slider.availableWidth - width)
        y: slider.topPadding + slider.availableHeight / 2 - height / 2
        width: 10
        height: 10
        radius: 5
        color: "#FFFFFF"
        visible: sliderHover.hovered || slider.pressed || slider.visualFocus
    }
}
