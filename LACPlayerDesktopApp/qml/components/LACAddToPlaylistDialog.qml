import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Dialog {
    id: dialog

    property var playlists: []
    property bool canCreate: true
    property int selectedPlaylistId: -1

    readonly property real uiScale: {
        const refHeight = parent ? parent.height : 1080
        return Math.max(0.85, Math.min(refHeight / 1080, 3.0))
    }
    readonly property int plusButtonWidth: Math.max(38, Math.round(width * 0.1))
    readonly property int plusButtonHeight: Math.max(34, Math.round(height * 0.055))
    readonly property int okButtonWidth: Math.max(72, Math.round(width * 0.2))
    readonly property int okButtonHeight: Math.max(36, Math.round(height * 0.062))

    signal playlistSelected(int playlistId)
    signal newPlaylistRequested()

    parent: Overlay.overlay
    width: parent ? Math.round(parent.width / 3) : 440
    height: parent ? Math.round((parent.height * 2) / 3) : 460
    x: parent ? Math.round((parent.width - width) / 2) : 0
    y: parent ? Math.round((parent.height - height) / 2) : 0
    modal: true
    padding: Math.max(16, Math.round(width * 0.04))
    closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutside
    header: null
    footer: null

    onAboutToShow: {
        selectedPlaylistId = -1
        collectionPicker.currentIndex = -1
    }

    background: Rectangle {
        color: "#1D202C"
        radius: Math.max(12, Math.round(dialog.width * 0.025))
        border.width: 1
        border.color: "#353B4F"
    }

    contentItem: ColumnLayout {
        width: dialog.availableWidth
        height: dialog.availableHeight
        spacing: Math.max(12, Math.round(dialog.height * 0.02))

        Item {
            Layout.fillWidth: true
            implicitHeight: Math.max(headerTexts.implicitHeight, dialog.plusButtonHeight)

            ColumnLayout {
                id: headerTexts

                anchors.left: parent.left
                anchors.right: plusButton.left
                anchors.rightMargin: Math.max(10, Math.round(dialog.width * 0.025))
                anchors.verticalCenter: parent.verticalCenter
                spacing: Math.max(2, Math.round(dialog.height * 0.004))

                Label {
                    Layout.fillWidth: true
                    text: "Add to playlist"
                    color: "#FFFFFF"
                    font.family: "Arial"
                    font.pixelSize: Math.max(18, Math.round(dialog.height * 0.032))
                    font.bold: true
                    elide: Text.ElideRight
                }

                Label {
                    Layout.fillWidth: true
                    text: "Choose a playlist for this track"
                    color: "#9FA8BD"
                    font.pixelSize: Math.max(12, Math.round(dialog.height * 0.02))
                    elide: Text.ElideRight
                }
            }

            LACActionButton {
                id: plusButton

                anchors.right: parent.right
                anchors.verticalCenter: parent.verticalCenter
                width: dialog.plusButtonWidth
                height: dialog.plusButtonHeight
                text: "+"
                font.pixelSize: Math.max(18, Math.round(dialog.plusButtonHeight * 0.5))
                enabled: dialog.canCreate
                Accessible.name: "Create New playlist"
                onClicked: dialog.newPlaylistRequested()
            }
        }

        Rectangle {
            Layout.fillWidth: true
            height: 1
            color: "#2E3346"
        }

        Item {
            Layout.fillWidth: true
            Layout.fillHeight: true

            LACCollectionList {
                id: collectionPicker

                showChevron: false
                anchors.fill: parent
                model: (dialog.playlists || []).filter(p => p && p.playlistId > 0)
                onGroupRequested: group => {
                    dialog.selectedPlaylistId = group.playlistId
                }
            }

            Label {
                anchors.centerIn: parent
                visible: collectionPicker.count === 0
                text: "No playlists yet."
                color: "#9FA8BD"
                font.pixelSize: Math.max(13, Math.round(dialog.height * 0.022))
            }
        }

        Rectangle {
            Layout.fillWidth: true
            height: 1
            color: "#2E3346"
            visible: dialog.selectedPlaylistId > 0
        }

        RowLayout {
            Layout.fillWidth: true
            visible: dialog.selectedPlaylistId > 0

            Item { Layout.fillWidth: true }

            LACActionButton {
                text: "OK"
                Layout.preferredWidth: dialog.okButtonWidth
                Layout.maximumWidth: dialog.okButtonWidth
                Layout.preferredHeight: dialog.okButtonHeight
                font.pixelSize: Math.max(14, Math.round(dialog.okButtonHeight * 0.4))
                onClicked: dialog.playlistSelected(dialog.selectedPlaylistId)
            }
        }
    }
}