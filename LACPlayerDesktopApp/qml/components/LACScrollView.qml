import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

ScrollView {
    id: scrollView

    background: Rectangle {
        color: "#1D202C"
    }
    
    padding: 24
    Layout.fillWidth: true
    Layout.fillHeight: true
    clip: true
    ScrollBar.horizontal.policy: ScrollBar.AlwaysOff

    contentWidth: availableWidth
    //contentHeight: contentColumn.implicitHeight

    /*ScrollBar.vertical: ScrollBar {
        parent: scrollView
        x: scrollView.mirrored ? 0 : scrollView.width - width
        y: 0
        height: scrollView.height
        policy: ScrollBar.AsNeeded

        background: Rectangle {
            implicitWidth: 8
            color: "#1D202C"
        }

        contentItem: Rectangle {
            implicitWidth: 8
            implicitHeight: 24
            radius: 4
            color: "#353B4F"
        }

        minimumSize: 24 / Math.max(scrollView.height, 1)
    }*/
}
