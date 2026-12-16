import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import LACPlayerModule
import QtQuick.Dialogs as Dialogs
import "../../components"

Rectangle {
    id: root
    color: "#1D202C"

    readonly property var tracks: MusicManager.tracks
    readonly property int currentTrackIndex: {
        const currentSource = String(PlayerManager.source)

        if (currentSource.length === 0)
            return -1
        for (let i = 0; i < root.tracks.length; ++i) {
            if (String(root.tracks[i].fileUrl) === currentSource)
                return i
        }
        return -1
    }

    property bool pageReady: false
    property bool shuffleEnabled: false
    property int repeatMode: 0
    property var playbackOrder: []

    readonly property int currentOrderIndex:
        playbackOrder.indexOf(currentTrackIndex)

    onTracksChanged: {
        if (pageReady)
            rebuildPlaybackOrder(currentTrackIndex)
    }

    onShuffleEnabledChanged: {
        if (pageReady)
            rebuildPlaybackOrder(currentTrackIndex)
    }

    Component.onCompleted: {
        pageReady = true
        if (visible)
            MusicManager.refreshTracks()
        rebuildPlaybackOrder(currentTrackIndex)
    }   

    onVisibleChanged: {
        if (pageReady && visible)
            MusicManager.refreshTracks()
    }

    Dialogs.MessageDialog {
        id: musicDialog
        buttons: Dialogs.MessageDialog.Ok
    }

    Connections {
        target: MusicManager

        function onNotificationRequested(title, message) {
            musicDialog.title = title
            musicDialog.text = message
            musicDialog.open()
        }
    }

    Connections {
        target: PlayerManager

        function onErrorOccurred(message) {
            musicDialog.title = "Playback Error"
            musicDialog.text = message
            musicDialog.open()
        }
        function onPlaybackFinished() {
            if (root.currentTrackIndex >= 0)
                root.playNext(true)
        }
    }

    ColumnLayout {
        anchors.top: parent.top
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.bottom: playbackBar.top
        anchors.leftMargin: 36
        anchors.rightMargin: 36
        anchors.topMargin: 32
        anchors.bottomMargin: 36
        spacing: 24

        RowLayout {
            Layout.fillWidth: true
            spacing: 12
            Label {
                text: "Music"
                color: "#FFFFFF"
                font.family: "Arial"
                font.pixelSize: 28
                font.bold: true
                Layout.fillWidth: true
            }
            Button {
                id: scanButton

                text: "Scan Music"
                enabled: !MusicManager.scanning
                Layout.preferredWidth: 130
                Layout.preferredHeight: 38
                font.bold: true
                hoverEnabled: true
                Accessible.name: text
                onClicked: MusicManager.scanMusic()
                Keys.onDownPressed: {
                    if (musicGrid.count > 0) {
                        if (musicGrid.currentIndex < 0)
                            musicGrid.currentIndex = 0
                        musicGrid.forceActiveFocus()
                    }
                }
                background: Rectangle {
                    radius: 10
                    border.width: 0

                    color: scanButton.down ? "#616777"
                        : scanButton.hovered ? "#898EA7"
                        : "#757E93"
                }

                contentItem:
                Text {
                    text: scanButton.text
                    color: "#FFFFFF"
                    font.family: "Arial"
                    font.pixelSize: 12
                    font.weight: Font.Bold
                    renderType: Text.NativeRendering

                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                }
            }
        }
        Label {
            text: "Your Library"
            color: "#FFFFFF"
            font.family: "Arial"
            font.pixelSize: 18
            font.bold: true
        }
        Label {
            text: root.tracks.length + (root.tracks.length === 1 ? " track" : " tracks")
            color: "#757E93"
            font.family: "Arial"
            font.pixelSize: 12
        }
        Item {
            Layout.fillWidth: true
            Layout.fillHeight: true
            GridView {
                id: musicGrid
                anchors.fill: parent
                clip: true
                model: root.tracks

                cellWidth: 168
                cellHeight: 222
                rightMargin: 8
                currentIndex: -1
                keyNavigationEnabled: true
                keyNavigationWraps: false
                boundsBehavior: Flickable.StopAtBounds
                ScrollBar.vertical: ScrollBar {
                    id: scrollBar
                    width: 8
                    policy: ScrollBar.AsNeeded
                    contentItem: Rectangle {
                        implicitWidth: 8
                        implicitHeight: 24
                        radius: 4
                        color: scrollBar.hovered || scrollBar.pressed ? "#757E93" : "#353B4F"
                    }
                    background: Rectangle { color: "#1D202C" }
                }
                Keys.onUpPressed: event => {
                    const columns = Math.max(1, Math.floor(width / cellWidth))
                    if (currentIndex < columns && scanButton.enabled)
                        scanButton.forceActiveFocus()
                    else
                        event.accepted = false
                }
                Keys.onEscapePressed: {
                    if (scanButton.enabled)
                        scanButton.forceActiveFocus()
                }
                delegate: Item {
                    id: tile
                    required property var modelData
                    required property int index
                    width: musicGrid.cellWidth
                    height: musicGrid.cellHeight
                    Accessible.role: Accessible.ListItem
                    Accessible.name: modelData.title + ", " + modelData.artist
                                     + ", " + modelData.duration
                    Rectangle {
                        width: 150
                        height: 200
                        radius: 10
                        color: cardMouse.containsMouse ? "#353B4F" : "#2B2D42"
                        border.width: 1
                        border.color: cardMouse.containsMouse ? "#757E93" : "#353B4F"
                        
                        Column {
                            anchors.fill: parent
                            anchors.margins: 12
                            spacing: 8
                            Item {
                                width: parent.width
                                height: width
                                Image {
                                    id: cover
                                    anchors.fill: parent
                                    source: tile.modelData.coverImageUrl || ""
                                    fillMode: Image.PreserveAspectCrop
                                    asynchronous: true
                                    cache: false
                                    sourceSize.width: 256
                                    sourceSize.height: 256
                                    visible: status === Image.Ready
                                    onStatusChanged: {
                                        if (status === Image.Error)
                                            console.warn("Music cover could not be loaded:", source)
                                    }
                                }
                                Text {
                                    anchors.centerIn: parent
                                    text: "♫"
                                    font.pixelSize: 42
                                    color: "#FFFFFF"
                                    visible: cover.status !== Image.Ready
                                }
                            }
                            Text {
                                width: parent.width
                                text: tile.modelData.title || "Untitled"
                                font.family: "Arial"
                                font.pixelSize: 13
                                font.bold: true
                                color: "#FFFFFF"
                                horizontalAlignment: Text.AlignHCenter
                                elide: Text.ElideRight
                            }
                            Text {
                                width: parent.width
                                text: (tile.modelData.artist || "Unknown artist")
                                      + " · " + tile.modelData.duration
                                font.family: "Arial"
                                font.pixelSize: 11
                                color: "#757E93"
                                horizontalAlignment: Text.AlignHCenter
                                elide: Text.ElideRight
                            }
                        }
                        MouseArea {
                            id: cardMouse
                            anchors.fill: parent
                            hoverEnabled: true
                            cursorShape: Qt.PointingHandCursor
                            onClicked: {
                                root.playTrack(tile.index, true)
                                musicGrid.forceActiveFocus()
                            }
                        }
                        ToolTip.visible: cardMouse.containsMouse
                        ToolTip.delay: 700
                        ToolTip.text: tile.modelData.title + "\n" + tile.modelData.artist
                                      + "\n" + tile.modelData.album
                    }
                }
            }
            Label {
                anchors.centerIn: parent
                width: parent.width
                visible: musicGrid.count === 0
                text: MusicManager.scanning ? "Scanning your music sources..."
                      : "Your music library is empty.\nGo to Settings to add your music folders."
                color: "#757E93"
                font.family: "Arial"
                font.pixelSize: 14
                wrapMode: Text.WordWrap
                horizontalAlignment: Text.AlignHCenter
            }
        }
    }

    LACPlaybackBar {
        id: playbackBar

        anchors.left: parent.left
        anchors.right: parent.right
        anchors.bottom: parent.bottom

        canGoPrevious: root.currentOrderIndex >= 0 && (root.currentOrderIndex > 0
                       || root.repeatMode === 1)
        canGoNext: root.currentOrderIndex >= 0 && (root.currentOrderIndex < root.playbackOrder.length - 1
                   || root.repeatMode === 1)
        shuffleEnabled: root.shuffleEnabled
        repeatMode: root.repeatMode
        canChangeOrder: root.tracks.length > 0 && PlayerManager.ready && !PlayerManager.loading

        onPreviousRequested: root.playPrevious()
        onNextRequested: root.playNext(false)

        onShuffleRequested: {
            root.shuffleEnabled = !root.shuffleEnabled
        }

        onRepeatRequested: {
            root.repeatMode = (root.repeatMode + 1) % 3
        }
    }

    function playTrack(index, startNewOrder)
    {
        if (index < 0 || index >= root.tracks.length)
            return

        if (!PlayerManager.ready || PlayerManager.loading)
            return

        if (startNewOrder)
            rebuildPlaybackOrder(index)

        const track = root.tracks[index]

        PlayerManager.open(
            track.fileUrl,
            {
                "title": track.title,
                "artist": track.artist,
                "coverImageUrl": track.coverImageUrl
            },
            false
        )

        musicGrid.currentIndex = index
        musicGrid.positionViewAtIndex(index, GridView.Contain)
    }

    function rebuildPlaybackOrder(anchorIndex)
    {
        const order = []
    
        for (let i = 0; i < root.tracks.length; ++i)
            order.push(i)

        if (root.shuffleEnabled) {
            for (let i = order.length - 1; i > 0; --i) {
                const j = Math.floor(Math.random() * (i + 1))
                const temporary = order[i]
                order[i] = order[j]
                order[j] = temporary
            }

            const anchorPosition = order.indexOf(anchorIndex)

            if (anchorPosition >= 0) {
                order.splice(anchorPosition, 1)
                order.unshift(anchorIndex)
            }
        }
        root.playbackOrder = order
    }

    function playNext(automatic)
    {
        const index = root.currentOrderIndex

        if (index < 0 || root.playbackOrder.length === 0)
            return
        if (automatic && root.repeatMode === 2) {
            root.playTrack(root.currentTrackIndex)
            return
        }
        if (index + 1 < root.playbackOrder.length) {
            root.playTrack(root.playbackOrder[index + 1])
            return
        }
        if (root.repeatMode === 1)
            root.playTrack(root.playbackOrder[0])
    }

    function playPrevious()
    {
        const index = root.currentOrderIndex

        if (index < 0 || root.playbackOrder.length === 0)
            return

        if (index > 0) {
            root.playTrack(root.playbackOrder[index - 1])
            return
        }

        if (root.repeatMode === 1) {
            root.playTrack(
                root.playbackOrder[root.playbackOrder.length - 1]
            )
        }
    }
}
