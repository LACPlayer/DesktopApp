import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

GridView {
    id: grid

    signal podcastRequested(var podcast)
    signal unsubscribeRequested(int podcastId)

    model: []
    clip: true
    currentIndex: -1
    keyNavigationEnabled: true
    boundsBehavior: Flickable.StopAtBounds

    cellWidth: Math.max(1, width / Math.max(1, Math.floor(width / 208)))
    cellHeight: 244

    onModelChanged: currentIndex = -1

    Keys.onReturnPressed: activateCurrent()
    Keys.onEnterPressed: activateCurrent()
    Keys.onMenuPressed: {
        if (currentItem)
            currentItem.openMenu()
    }

    delegate: Button {
        id: card

        required property var modelData
        required property int index

        width: Math.max(0, grid.cellWidth - 18)
        height: 224
        padding: 12
        hoverEnabled: true

        Accessible.name: modelData.title + ", " + modelData.episodeCount + " episodes"

        background: Rectangle {
            radius: 10
            color: card.hovered || card.visualFocus ? "#353B4F" : "#2B2D42"

            border.width: 1
            border.color: card.visualFocus
                || (card.GridView.isCurrentItem && grid.activeFocus) ? "#C7C9D3" : "#353B4F"
        }

        contentItem: ColumnLayout {
            spacing: 8

            Item {
                Layout.fillWidth: true
                Layout.preferredHeight: 120

                Image {
                    id: cover

                    anchors.fill: parent
                    source: card.modelData.coverImageUrl || ""
                    sourceSize: Qt.size(240, 240)
                    asynchronous: true
                    fillMode: Image.PreserveAspectFit
                    visible: status === Image.Ready
                }

                Label {
                    anchors.centerIn: parent
                    visible: cover.status !== Image.Ready

                    text: "🎙"
                    color: "#C7C9D3"
                    font.pixelSize: 42
                }
            }

            Label {
                Layout.fillWidth: true

                text: card.modelData.title || "Untitled podcast"
                textFormat: Text.PlainText
                color: "#FFFFFF"
                font.family: "Arial"
                font.pixelSize: 13
                font.bold: true

                horizontalAlignment: Text.AlignHCenter
                elide: Text.ElideRight
            }

            Label {
                Layout.fillWidth: true

                text: card.modelData.author || "Unknown author"
                textFormat: Text.PlainText
                color: "#9FA8BD"
                font.pixelSize: 11

                horizontalAlignment: Text.AlignHCenter
                elide: Text.ElideRight
            }

            Label {
                Layout.fillWidth: true

                text: card.modelData.episodeCount + " episodes"
                color: "#9FA8BD"
                font.pixelSize: 11

                horizontalAlignment: Text.AlignHCenter
            }
        }

        LACIconButton {
            id: moreButton

            anchors.top: parent.top
            anchors.right: parent.right
            anchors.margins: 6
            width: 32
            height: 32
            z: 1

            iconSource: "qrc:/assets/icons/more.png"
            hint: "More options"
            Accessible.name: "More options for " + card.modelData.title

            onActiveFocusChanged: {
                if (activeFocus)
                    grid.currentIndex = card.index
            }

            onClicked: card.openMenu()

            Keys.onEscapePressed: grid.forceActiveFocus()
            Keys.onLeftPressed: grid.forceActiveFocus()
        }

        Menu {
            id: podcastMenu

            parent: card
            x: Math.max(0, card.width - width - 6)
            y: moreButton.y + moreButton.height
            width: 180
            padding: 4

            background: Rectangle {
                color: "#2B2D42"
                radius: 8
                border.width: 1
                border.color: "#353B4F"
            }

            MenuItem {
                id: unsubscribeItem

                text: "Unsubscribe"
                Accessible.name: "Unsubscribe from " + card.modelData.title
                contentItem: Text {
                    text: unsubscribeItem.text
                    color: "#FFFFFF"
                    font.family: "Arial"
                    font.pixelSize: 13
                    verticalAlignment: Text.AlignVCenter
                }

                background: Rectangle {
                    radius: 6
                    color: unsubscribeItem.highlighted ? "#414656" : "transparent"
                }

                onTriggered: {
                    const podcastId = card.modelData.id
                    podcastMenu.close()
                    Qt.callLater(function() {
                        grid.unsubscribeRequested(podcastId)
                    })
                }
            }
        }

        onClicked: {
            grid.currentIndex = index
            grid.podcastRequested(modelData)
        }

        function openMenu()
        {
            grid.currentIndex = card.index
            podcastMenu.open()
        }
    }

    ScrollBar.vertical: ScrollBar {
        policy: ScrollBar.AsNeeded
    }

    function activateCurrent()
    {
        if (currentIndex >= 0 && currentIndex < count)
            podcastRequested(model[currentIndex])
    }
}