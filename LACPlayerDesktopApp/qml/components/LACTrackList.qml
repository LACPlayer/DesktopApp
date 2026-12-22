import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

ListView {
    id: list

    property bool actionsEnabled: true
    property bool actionsVisible: true
    property bool playbackEnabled: true

    signal trackRequested(int trackId)
    signal favoriteRequested(int trackId)
    signal playlistRequested(int trackId)
    signal topRequested()
    signal backRequested()
    signal addToQueueRequested(var track)

    model: []
    clip: true
    spacing: 8
    currentIndex: -1
    keyNavigationEnabled: true
    boundsBehavior: Flickable.StopAtBounds
    onModelChanged: currentIndex = -1

    Keys.onReturnPressed: activateCurrent()
    Keys.onEnterPressed: activateCurrent()
    Keys.onEscapePressed: backRequested()
    Keys.onUpPressed: event => {
        if (currentIndex <= 0)
            topRequested()
        else
            event.accepted = false
    }    
    delegate: Rectangle {
        id: row
        required property var modelData
        required property int index

        width: Math.max(0, list.width - 14)
        height: 72
        radius: 8
        color: mouse.containsMouse || (ListView.isCurrentItem && list.activeFocus)
               ? "#353B4F" : "#2B2D42"
        Accessible.role: Accessible.ListItem
        Accessible.name: (modelData.title || "Untitled") + ", "
                         + (modelData.artist || "Unknown artist")

        MouseArea {
            id: mouse
            anchors.fill: parent
            hoverEnabled: true
            cursorShape: Qt.PointingHandCursor
            enabled: list.playbackEnabled
            onClicked: {
                list.currentIndex = row.index
                list.forceActiveFocus()
                list.trackRequested(row.modelData.id)
            }
        }

        RowLayout {
            anchors.fill: parent
            anchors.margins: 10
            spacing: 12

            Rectangle {
                Layout.preferredWidth: 52
                Layout.preferredHeight: 52
                color: "#353B4F"
                radius: 6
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
                    text: "♫"
                    color: "#C7C9D3"
                    font.pixelSize: 26
                    visible: cover.status !== Image.Ready
                }
            }

            ColumnLayout {
                Layout.fillWidth: true
                Layout.minimumWidth: 0
                spacing: 5
                Label {
                    Layout.fillWidth: true
                    text: row.modelData.title || "Untitled"
                    color: "white"
                    font.family: "Arial"
                    font.pixelSize: 13
                    font.bold: true
                    elide: Text.ElideRight
                }
                Label {
                    Layout.fillWidth: true
                    text: row.modelData.artist || "Unknown artist"
                    color: "#9FA8BD"
                    font.family: "Arial"
                    font.pixelSize: 11
                    elide: Text.ElideRight
                }
            }

            Label {
                Layout.preferredWidth: row.width * 0.22
                visible: row.width >= 650
                text: row.modelData.album || "Unknown album"
                color: "#9FA8BD"
                elide: Text.ElideRight
            }
            Label {
                Layout.preferredWidth: 42
                text: row.modelData.duration || "0:00"
                color: "#9FA8BD"
                font.pixelSize: 12
                horizontalAlignment: Text.AlignRight
            }

            Button {
                id: favorite

                Layout.preferredWidth: 32
                Layout.preferredHeight: 32
                visible: list.actionsVisible
                text: row.modelData.isFavorite ? "♥" : "♡"
                enabled: list.actionsEnabled
                hoverEnabled: true
                Accessible.name: row.modelData.isFavorite
                                 ? "Remove from favorites" : "Add to favorites"
                ToolTip.visible: hovered
                ToolTip.text: Accessible.name
                background: Rectangle {
                    radius: 6
                    color: favorite.down ? "#41485D"
                           : favorite.hovered || favorite.visualFocus ? "#414656" : "transparent"
                }
                contentItem: Text {
                    text: favorite.text
                    color: favorite.enabled ? "#C2CEFF" : "#757E93"
                    font.pixelSize: 23
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                }
                onClicked: list.favoriteRequested(row.modelData.id)
            }

            Button {
                id: add

                Layout.preferredWidth: 32
                Layout.preferredHeight: 32
                visible: list.actionsVisible
                enabled: list.actionsEnabled
                hoverEnabled: true
                Accessible.name: "Add to playlist"
                ToolTip.visible: hovered
                ToolTip.text: "Add to playlist"
                background: Rectangle {
                    radius: 6
                    color: add.down ? "#41485D"
                           : add.hovered || add.visualFocus ? "#414656" : "transparent"
                }
                contentItem: Text {
                     Image {
                        anchors.centerIn: parent

                        width: 20
                        height: 20
                        source: "qrc:/assets/icons/addToPlaylist.png"
                        fillMode: Image.PreserveAspectFit
                    }
                }
                onClicked: list.playlistRequested(row.modelData.id)
            }

            Button {
                id: addToQueueButton

                Layout.preferredWidth: 32
                Layout.preferredHeight: 32
                visible: list.actionsVisible
                hoverEnabled: true

                Accessible.name: "Add to queue"

                ToolTip.visible: hovered
                ToolTip.text: "Add to queue"

                background: Rectangle {
                    radius: 6

                    color: addToQueueButton.down ? "#41485D"
                        : addToQueueButton.hovered || addToQueueButton.visualFocus
                            ? "#414656" : "transparent"
                }

                contentItem: Item {
                    Image {
                        anchors.centerIn: parent

                        width: 20
                        height: 20
                        source: "qrc:/assets/icons/addToQueue.png"
                        fillMode: Image.PreserveAspectFit
                    }
                }
                onClicked: list.addToQueueRequested(row.modelData)
            }
        }
    }

    ScrollBar.vertical: ScrollBar {
        id: scroll
        width: 8
        hoverEnabled: true
        policy: ScrollBar.AsNeeded
        contentItem: Rectangle {
            implicitWidth: 8
            implicitHeight: 24
            radius: 4
            color: scroll.hovered || scroll.pressed ? "#757E93" : "#353B4F"
        }
        background: Rectangle { color: "transparent" }
    }

    function activateCurrent()
    {
        if (!playbackEnabled)
            return
        if (currentIndex >= 0 && currentIndex < count)
            trackRequested(model[currentIndex].id)
    }

    function selectTrack(trackId)
    {
        currentIndex = -1
        for (let i = 0; i < count; ++i) {
            if (model[i].id === trackId) {
                currentIndex = i
                positionViewAtIndex(i, ListView.Contain)
                return
            }
        }
    }
}