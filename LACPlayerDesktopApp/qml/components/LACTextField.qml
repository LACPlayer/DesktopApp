import QtQuick
import QtQuick.Controls

TextField {
    id: textField

    background: Rectangle {
        color: "#FFFFFF"
        radius: 12
        border.color: textField.activeFocus ? "#2b2d42" : "#000000"
        border.width: textField.activeFocus ? 1.5 : 1
    }
    
    color: "#1D202C"
    placeholderTextColor: "#757E93"
    topPadding: 13
    bottomPadding: 13
    leftPadding: 18
    rightPadding: 18
}
