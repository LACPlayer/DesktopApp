import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

GridView {
    id: grid

    signal podcastRequested(var podcast)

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

        onClicked: {
            grid.currentIndex = index
            grid.podcastRequested(modelData)
        }
    }

    ScrollBar.vertical: ScrollBar {
        policy: ScrollBar.AsNeeded
    }

    function activateCurrent() {
        if (currentIndex >= 0 && currentIndex < count)
            podcastRequested(model[currentIndex])
    }
}