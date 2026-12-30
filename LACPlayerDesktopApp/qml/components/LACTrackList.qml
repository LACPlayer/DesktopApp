import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

ListView {
    id: list

    property bool actionsEnabled: true
    property bool actionsVisible: true
    property bool playbackEnabled: true
    property bool favoriteVisible: true
    property bool playlistVisible: true
    property bool downloadVisible: false
    property var downloadStates: ({})

    signal trackRequested(int trackId)
    signal favoriteRequested(int trackId)
    signal playlistRequested(int trackId)
    signal downloadRequested(int trackId)
    signal topRequested()
    signal backRequested()
    signal addToQueueRequested(var track)
    signal removeDownloadRequested(int trackId)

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
        readonly property var transfer: list.downloadStates[String(modelData.id)] || ({})
        readonly property string transferState: transfer.state || "idle"
        readonly property bool downloaded: modelData.isDownloaded === true
        readonly property bool transferring:
            transferState === "queued" || transferState === "downloading"
        readonly property string transferText:
            downloaded ? "Downloaded" : transferState === "queued"
            ? "Queued" : transferState === "downloading"
            ? (transfer.progress >= 0 ? "Downloading " + transfer.progress + "%" : "Downloading…")
            : transferState === "error" ? "Download failed — " + transfer.error : ""

        width: Math.max(0, list.width - 14)
        height: 72
        radius: 8
        color: mouse.containsMouse || (ListView.isCurrentItem && list.activeFocus)
                ? "#353B4F" : "#2B2D42"

        Accessible.role: Accessible.ListItem
        Accessible.name:
            (modelData.title || "Untitled") + ", " + (modelData.artist || "Unknown artist")

        Keys.onEscapePressed: list.backRequested()
        Keys.onLeftPressed: list.forceActiveFocus()
        Keys.onDownPressed: {
            list.currentIndex = Math.min(row.index + 1, list.count - 1)
            list.forceActiveFocus()
        }
        Keys.onUpPressed: {
            if (row.index <= 0) {
                list.topRequested()
            } else {
                list.currentIndex = row.index - 1
                list.forceActiveFocus()
            }
        }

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
                    text: row.modelData.type === "podcast" ? "🎙" : "♫"
                    color: "#C7C9D3"
                    font.pixelSize: 26
                    visible: cover.status !== Image.Ready
                }
            }

            ColumnLayout {
                Layout.fillWidth: true
                Layout.minimumWidth: 0
                spacing: 3
                Label {
                    Layout.fillWidth: true
                    text: row.modelData.title || "Untitled"
                    textFormat: Text.PlainText
                    color: "white"
                    font.family: "Arial"
                    font.pixelSize: 13
                    font.bold: true
                    elide: Text.ElideRight
                }
                Label {
                    Layout.fillWidth: true
                    text: row.modelData.artist || "Unknown artist"
                    textFormat: Text.PlainText
                    color: "#9FA8BD"
                    font.family: "Arial"
                    font.pixelSize: 11
                    elide: Text.ElideRight
                }
                Label {
                    Layout.fillWidth: true
                    visible: list.downloadVisible && row.transferText.length > 0
                    text: row.transferText
                    textFormat: Text.PlainText
                    color: row.transferState === "error" ? "#FFB4AB" : "#C7C9D3"
                    font.pixelSize: 11
                    elide: Text.ElideRight
                }
            }

            Label {
                Layout.preferredWidth: row.width * 0.22
                visible: row.width >= 650
                text: row.modelData.album || "Unknown album"
                textFormat: Text.PlainText
                color: "#9FA8BD"
                elide: Text.ElideRight
            }
            Label {
                Layout.preferredWidth: 58
                text: row.modelData.duration || "0:00"
                color: "#9FA8BD"
                font.pixelSize: 12
                horizontalAlignment: Text.AlignRight
                elide: Text.ElideRight
            }

            LACIconButton {
                id: favorite

                Layout.preferredWidth: 32
                Layout.preferredHeight: 32
                visible: list.actionsVisible && list.favoriteVisible
                enabled: list.actionsEnabled
                iconSource: ""
                checked: row.modelData.isFavorite === true
                hint: checked ? "Remove from favorites" : "Add to favorites"
                Accessible.name: hint
                ToolTip.visible: hovered || visualFocus
                ToolTip.text: hint

                contentItem: Text {
                    text: favorite.checked ? "♥" : "♡"
                    color: favorite.enabled ? "#C2CEFF" : "#757E93"
                    font.pixelSize: 23
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                }

                KeyNavigation.right: add

                onActiveFocusChanged: {
                    if (activeFocus)
                        list.currentIndex = row.index
                }
                onClicked: list.favoriteRequested(row.modelData.id)
            }

            LACIconButton {
                id: add

                Layout.preferredWidth: 32
                Layout.preferredHeight: 32
                visible: list.actionsVisible && list.playlistVisible
                enabled: list.actionsEnabled
                iconSource: "qrc:/assets/icons/addToPlaylist.png"
                hint: "Add to playlist"
                Accessible.name: hint
                ToolTip.visible: hovered || visualFocus
                ToolTip.text: hint

                KeyNavigation.left: favorite
                KeyNavigation.right: downloadButton

                onActiveFocusChanged: {
                    if (activeFocus)
                        list.currentIndex = row.index
                }

                onClicked: list.playlistRequested(row.modelData.id)
            }

            LACIconButton {
                id: downloadButton

                Layout.preferredWidth: 32
                Layout.preferredHeight: 32
                visible: list.actionsVisible && list.downloadVisible
                enabled: list.actionsEnabled && !row.transferring
                    && (row.downloaded || row.modelData.downloadable === true)
                iconSource: row.downloaded ? "qrc:/assets/icons/trash.png"
                    : "qrc:/assets/icons/download.png"
                    
                hint: row.downloaded ? "Delete downloaded episode"
                    : row.transferring ? row.transferText
                    : row.transferState === "error" ? "Retry download"
                    : "Download episode"

                Accessible.name: hint
                ToolTip.visible: hovered || visualFocus
                ToolTip.text: !row.downloaded && row.transferState === "error"
                    ? "Retry download: " + row.transfer.error : hint

                KeyNavigation.left: add
                KeyNavigation.right: addToQueueButton

                onActiveFocusChanged: {
                    if (activeFocus)
                        list.currentIndex = row.index
                }

                onClicked: {
                    if (row.downloaded)
                        list.removeDownloadRequested(row.modelData.id)
                    else
                        list.downloadRequested(row.modelData.id)
                }
           }

            LACIconButton {
                id: addToQueueButton

                Layout.preferredWidth: 32
                Layout.preferredHeight: 32
                visible: list.actionsVisible
                enabled: list.actionsEnabled
                iconSource: "qrc:/assets/icons/addToQueue.png"
                hint: "Add to queue"
                Accessible.name: hint
                ToolTip.visible: hovered || visualFocus
                ToolTip.text: hint

                KeyNavigation.left: downloadButton

                onActiveFocusChanged: {
                    if (activeFocus)
                        list.currentIndex = row.index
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
        if (playbackEnabled && currentIndex >= 0 && currentIndex < count)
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

    function focusActions()
    {
        for (const button of [favorite, add, downloadButton, addToQueueButton]) {
            if (button.visible && button.enabled) {
                button.forceActiveFocus()
                return
            }
        }
    }
}