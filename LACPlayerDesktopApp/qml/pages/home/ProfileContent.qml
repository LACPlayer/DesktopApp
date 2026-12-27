import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QtQuick.Dialogs
import LACPlayerModule

ColumnLayout {
    id: profilePageContentColumn

    spacing: 24

    MessageDialog {
        id: logoutDialog
        title: "Account logging out"
        text: "Are you sure you want to log out?"
        buttons: MessageDialog.Ok | MessageDialog.Cancel

        onAccepted: {
            contentStack.currentIndex = Globals.CategoryIndex.Home
            mainWindow.goToPage(Globals.PageIndex.Login)
        }

        onRejected: {
            logoutDialog.close()
        }
    }

    Button {
        id: logoutBtn

        Layout.preferredWidth: 150
        Layout.preferredHeight: 38

        background: Rectangle {
            color: logoutBtn.pressed ? "#616777" : (logoutBtn.hovered ? "#898ea7" : '#da1f1f')
            border.width: 0
            radius: 10
        }

        contentItem: Text {
            text: "Log Out"
            color: "#FFFFFF"
            font.pixelSize: 13
            font.weight: 700
            horizontalAlignment: Text.AlignHCenter
            verticalAlignment: Text.AlignVCenter
        }

        onClicked: {
            logoutDialog.open()
        }
    }
}
