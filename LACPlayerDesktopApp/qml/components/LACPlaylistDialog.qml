import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Dialog {
    id: dialog

    property var existingNames: []
    property string validationError: ""
    signal nameSubmitted(string name)

    parent: Overlay.overlay
    x: parent ? Math.round((parent.width - width) / 2) : 0
    y: parent ? Math.round((parent.height - height) / 2) : 0
    width: Math.min(380, parent ? parent.width - 32 : 380)
    focus: true
    padding: 24
    closePolicy: Popup.CloseOnEscape
    header: null
    footer: null

    background: Rectangle {
        color: "#2B2D42"
        radius: 12
        border.color: "#353B4F"
    }

    contentItem: ColumnLayout {
        spacing: 18
        Label {
            text: "Create New playlist"
            color: "white"
            font.family: "Arial"
            font.pixelSize: 20
            font.bold: true
        }
        LACTextField {
            id: nameField

            Layout.fillWidth: true
            placeholderText: "Playlist name"
            onTextEdited: dialog.validationError = ""
            onAccepted: dialog.submitName()
        }

        Label {
            Layout.fillWidth: true
            text: dialog.validationError
            visible: text.length > 0
            color: "#FFA6AD"
            wrapMode: Text.WordWrap
            font.pixelSize: 12
        }
        RowLayout {
            Layout.fillWidth: true
            spacing: 12
            Item { Layout.fillWidth: true }
            LACActionButton {
                text: "Cancel"
                implicitWidth: 95
                onClicked: dialog.reject()
            }
            LACActionButton {
                text: "Create"
                implicitWidth: 95
                onClicked: dialog.submitName()
            }
        }
    }

    onOpened: {
        nameField.clear()
        validationError = ""
        nameField.forceActiveFocus()
    }

    function submitName() {
        const name = nameField.text.trim()
        if (name.length === 0) {
            validationError = "Please enter a playlist name."
            return
        }
        for (let i = 0; i < existingNames.length; ++i) {
            if (String(existingNames[i]).toLowerCase() === name.toLowerCase()) {
                validationError = "A playlist with this name already exists."
                return
            }
        }
        nameSubmitted(name)
        accept()
    }
}
