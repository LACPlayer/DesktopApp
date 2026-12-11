import QtQuick
import QtQuick.Controls

Page {
    id: homePage

    property color backgroundColor

    background: Rectangle {
        color: homePage.backgroundColor
    }

    Text {
        text: "This is the homepage!"
        color: "#FFFFFF"
    }
}
