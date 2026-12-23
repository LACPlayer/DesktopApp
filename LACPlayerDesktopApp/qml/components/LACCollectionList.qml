import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

ListView {
    id: list

    property bool selectionMode: false
    property int selectedPlaylistId: -1
    property bool showChevron: true

    signal groupRequested(var group)
    signal topRequested()

    model: []
    clip: true
    spacing: 8
    currentIndex: -1
    keyNavigationEnabled: true
    boundsBehavior: Flickable.StopAtBounds
    onModelChanged: currentIndex = -1
    Keys.onUpPressed: event => {
        if (currentIndex <= 0) list.topRequested()
        else event.accepted = false
    }
    Keys.onReturnPressed: list.activateCurrent()
    Keys.onEnterPressed: list.activateCurrent()
    Keys.onEscapePressed: list.topRequested()

    delegate: Button {
        id: row

        required property var modelData
        required property int index
        readonly property int playlistId: modelData && modelData.playlistId !== undefined
                                        ? modelData.playlistId : -1
        readonly property bool isSelected: list.selectionMode && modelData.playlistId === list.selectedPlaylistId
        readonly property int trackCount: modelData && modelData.trackCount !== undefined
                                      ? modelData.trackCount : 0
        width: Math.max(0, list.width - 12)
        height: 72
        padding: 10
        hoverEnabled: true
        Accessible.name: modelData.title + ", " + modelData.trackCount + " tracks"
        background: Rectangle {
            radius: 8
            color: row.hovered ? "#353B4F" : "#2B2D42"
            border.width: row.visualFocus || (row.ListView.isCurrentItem && list.activeFocus) ? 2 : 0
            border.color: "#C7C9D3"
        }
        contentItem: RowLayout {
            spacing: 12
            Rectangle {
                Layout.preferredWidth: 52
                Layout.preferredHeight: 52
                color: "#353B4F"
                clip: true
                Image {
                    id: cover
                    anchors.fill: parent
                    source: row.modelData.coverImageUrl || ""
                    sourceSize: Qt.size(104, 104)
                    fillMode: Image.PreserveAspectCrop
                    asynchronous: true
                    visible: status === Image.Ready
                }
                Label {
                    anchors.centerIn: parent
                    text: row.modelData.key === "liked" ? "♥" : "♫"
                    color: "#C2CEFF"
                    font.pixelSize: 26
                    visible: cover.status !== Image.Ready
                }
            }
            ColumnLayout {
                Layout.fillWidth: true
                Layout.minimumWidth: 0
                Label {
                    Layout.fillWidth: true
                    text: row.modelData.title
                    color: "white"
                    font.bold: true
                    elide: Text.ElideRight
                }
                Label {
                    Layout.fillWidth: true
                    text: (row.modelData.subtitle ? row.modelData.subtitle + " · " : "")
                          + row.modelData.trackCount + " tracks"
                    color: "#9FA8BD"
                    elide: Text.ElideRight
                }
            }
            Label {
                visible: list.showChevron
                text: "›"
                color: "#C7C9D3"
                font.pixelSize: 24
            }
        }
        onClicked: {
            list.currentIndex = index
            list.groupRequested(modelData)
        }
    }
    ScrollBar.vertical: ScrollBar { policy: ScrollBar.AsNeeded }

    function activateCurrent() {
        if (currentIndex < 0 || currentIndex >= count)
            return
        const item = itemAtIndex(currentIndex)
        if (item && item.modelData) {
            list.groupRequested(item.modelData)
        } else if (Array.isArray(model) && model[currentIndex]) {
            list.groupRequested(model[currentIndex])
        }
    }
}