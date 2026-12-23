import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import LACPlayerModule

ApplicationWindow {
    id: mainWindow

    color: "#1D202C"

    title: "LACPlayer"
    visible: true
    width: 1120
    height: 720
    minimumWidth: 900
    minimumHeight: 600

    background: Rectangle {
        color: mainWindow.color
    }

    function goToPage(index)
    {
        mainStack.currentIndex = index
    }

    StackLayout {
        id: mainStack
        anchors.fill: parent
        currentIndex: Enum.PageIndex.Login

        RegisterPage {
            backgroundColor: mainWindow.color
        }

        LoginPage {
            backgroundColor: mainWindow.color
        }

        HomePage {
            backgroundColor: mainWindow.color
        }
    }
}
