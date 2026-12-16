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
    readonly property int currentTrackIndex: MusicManager.trackIndexForSource(PlayerManager.source)

    property bool pageReady: false
    property bool shuffleEnabled: false
    property int repeatMode: 0
    property var playbackOrder: []

    // Données temporaires pour l'interface.
    property string panelMode: ""
    property var previewPlaylists: []
    property int likedSongCount: 0

    //TODO: Connect to home page later
    signal queueRequested()
    readonly property int currentOrderIndex: playbackOrder.indexOf(currentTrackIndex)

    onTracksChanged: {
        if (pageReady)
            rebuildTrackOrder(MusicManager.trackIndexForSource(PlayerManager.source))
    }

    onShuffleEnabledChanged: {
        if (pageReady)
            rebuildTrackOrder(currentTrackIndex)
    }

    Component.onCompleted: {
        pageReady = true
        if (visible)
            MusicManager.refreshTracks()
        rebuildTrackOrder(currentTrackIndex)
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
                root.playNext(false)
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
                Layout.fillWidth: true

                text: "Music"
                color: "#FFFFFF"
                font.family: "Arial"
                font.pixelSize: 28
                font.bold: true
            }

            LACActionButton {
                id: queueButton

                Layout.preferredWidth: 90
                Layout.preferredHeight: 38
                text: "Queue"
                onClicked: root.queueRequested()
            }

            LACActionButton {
                id: playlistButton

                Layout.preferredWidth: 130
                Layout.preferredHeight: 38
                text: "Playlist"
                checked: root.panelMode === "playlists"
                onClicked: root.togglePanel("playlists")
            }

            LACActionButton {
                id: scanButton

                Layout.preferredWidth: 130
                Layout.preferredHeight: 38

                text: "Scan Music"
                enabled: !MusicManager.scanning
                onClicked: MusicManager.scanMusic()

                Keys.onDownPressed: {
                    if (musicList.count > 0) {
                        if (musicList.currentIndex < 0)
                            musicList.currentIndex = 0
                        musicList.forceActiveFocus()
                    }
                }
            }
        }

        RowLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 18

            ColumnLayout {
                Layout.fillWidth: true
                Layout.fillHeight: true
                Layout.minimumWidth: 200

                spacing: 24

                Label {
                    text: "Your Library"
                    color: "#FFFFFF"
                    font.family: "Arial"
                    font.pixelSize: 18
                    font.bold: true
                }

                Label {
                    text: root.tracks.length
                          + (root.tracks.length === 1
                             ? " track" : " tracks")

                    color: "#757E93"
                    font.family: "Arial"
                    font.pixelSize: 12
                }

                Item {
                    Layout.fillWidth: true
                    Layout.fillHeight: true

                    ListView {
                        id: musicList

                        anchors.fill: parent
                        clip: true
                        model: root.tracks

                        spacing: 8
                        currentIndex: -1
                        keyNavigationEnabled: true
                        keyNavigationWraps: false
                        boundsBehavior: Flickable.StopAtBounds

                        ScrollBar.vertical: ScrollBar {
                            id: scrollBar

                            width: 8
                            hoverEnabled: true

                            policy: root.panelMode !== ""
                                    ? ScrollBar.AlwaysOff
                                    : ScrollBar.AsNeeded

                            contentItem: Rectangle {
                                implicitWidth: 8
                                implicitHeight: 24
                                radius: 4

                                color: scrollBar.hovered || scrollBar.pressed
                                       ? "#757E93" : "#353B4F"
                            }

                            background: Rectangle {
                                color: "transparent"
                            }
                        }

                        Keys.onUpPressed: event => {
                            if (currentIndex <= 0 && scanButton.enabled)
                                scanButton.forceActiveFocus()
                            else
                                event.accepted = false
                        }

                        Keys.onReturnPressed: {
                            if (currentIndex >= 0)
                                root.playTrack(currentIndex, true)
                        }

                        Keys.onEnterPressed: {
                            if (currentIndex >= 0)
                                root.playTrack(currentIndex, true)
                        }

                        Keys.onEscapePressed: {
                            if (scanButton.enabled)
                                scanButton.forceActiveFocus()
                        }

                        delegate: Rectangle {
                            id: trackRow

                            required property var modelData
                            required property int index

                            readonly property bool keyboardSelected:
                                ListView.isCurrentItem && musicList.activeFocus

                            width: Math.max(0, musicList.width - 14)
                            height: 72
                            radius: 8

                            color: trackMouse.containsMouse || keyboardSelected
                                   ? "#353B4F" : "#2B2D42"

                            border.width: keyboardSelected ? 2 : 0
                            border.color: "#C7C9D3"

                            Accessible.role: Accessible.ListItem
                            Accessible.name:
                                (modelData.title || "Untitled")
                                + ", "
                                + (modelData.artist || "Unknown artist")
                                + ", "
                                + (modelData.duration || "0:00")

                            RowLayout {
                                anchors.fill: parent
                                anchors.leftMargin: 12
                                anchors.rightMargin: 16
                                anchors.topMargin: 10
                                anchors.bottomMargin: 10

                                spacing: 14

                                Rectangle {
                                    Layout.preferredWidth: 52
                                    Layout.preferredHeight: 52

                                    color: "#353B4F"
                                    radius: 6
                                    clip: true

                                    Image {
                                        id: trackCover

                                        anchors.fill: parent
                                        source: trackRow.modelData.coverImageUrl || ""
                                        sourceSize.width: 104
                                        sourceSize.height: 104

                                        fillMode: Image.PreserveAspectCrop
                                        asynchronous: true
                                        visible: status === Image.Ready
                                        onStatusChanged: {
                                            if (status === Image.Error) {
                                                console.warn("Music cover error:", source)
                                            }
                                        }
                                    }
                                    Label {
                                        anchors.centerIn: parent

                                        text: "♫"
                                        color: "#C7C9D3"
                                        font.pixelSize: 26
                                        visible: trackCover.status !== Image.Ready
                                    }
                                }

                                ColumnLayout {
                                    Layout.fillWidth: true
                                    Layout.minimumWidth: 0
                                    spacing: 5

                                    Label {
                                        Layout.fillWidth: true
                                        text: trackRow.modelData.title || "Untitled"
                                        color: "#FFFFFF"
                                        font.family: "Arial"
                                        font.pixelSize: 13
                                        font.bold: true
                                        elide: Text.ElideRight
                                    }
                                    Label {
                                        Layout.fillWidth: true
                                        text: trackRow.modelData.artist || "Unknown artist"
                                        color: "#9FA8BD"
                                        font.family: "Arial"
                                        font.pixelSize: 11
                                        elide: Text.ElideRight
                                    }
                                }

                                Label {
                                    Layout.preferredWidth: trackRow.width * 0.25
                                    Layout.minimumWidth: 0
                                    visible: trackRow.width >= 600
                                    text: trackRow.modelData.album || "Unknown album"
                                    color: "#9FA8BD"
                                    font.family: "Arial"
                                    font.pixelSize: 12
                                    elide: Text.ElideRight
                                }

                                Label {
                                    Layout.preferredWidth: 48
                                    visible: trackRow.width >= 280
                                    text: trackRow.modelData.duration || "0:00"
                                    color: "#9FA8BD"
                                    font.family: "Arial"
                                    font.pixelSize: 12
                                    horizontalAlignment: Text.AlignRight
                                }
                            }

                            MouseArea {
                                id: trackMouse

                                anchors.fill: parent
                                hoverEnabled: true
                                cursorShape: Qt.PointingHandCursor
                                onClicked: {
                                    root.playTrack(trackRow.index, true)
                                    musicList.forceActiveFocus()
                                }
                            }

                            // ToolTip.visible: trackMouse.containsMouse
                            // ToolTip.delay: 700
                            // ToolTip.text:
                            //     (trackRow.modelData.title || "Untitled")
                            //     + "\n"
                            //     + (trackRow.modelData.artist || "Unknown artist")
                            //     + "\n"
                            //     + (trackRow.modelData.album || "Unknown album")
                        }
                    }

                    Label {
                        anchors.centerIn: parent
                        width: parent.width
                        visible: musicList.count === 0
                        text: MusicManager.scanning
                              ? "Scanning your music sources..."
                              : "Your music library is empty.\n"
                                + "Go to Settings to add your music folders."

                        color: "#757E93"
                        font.family: "Arial"
                        font.pixelSize: 14
                        wrapMode: Text.WordWrap
                        horizontalAlignment: Text.AlignHCenter
                    }
                }
            }

            MusicPanel {
                id: musicPanel

                Layout.preferredWidth: Math.min(380, root.width * 0.45)
                Layout.fillHeight: true
                visible: root.panelMode === "playlists"
                playlists: root.previewPlaylists
                likedSongCount: root.likedSongCount

                onCloseRequested: root.closePanel()
                onCreatePlaylistRequested: playlistDialog.open()
            }
        }
    }

    LACPlaybackBar {
        id: playbackBar

        anchors.left: parent.left
        anchors.right: parent.right
        anchors.bottom: parent.bottom

        // TODO: If in "All" section disable previous, next, shuffle, repeat
        // Only in "Album" or "Artist" when click on play and when Queue is not empty
        canGoPrevious: root.currentOrderIndex >= 0 && (root.currentOrderIndex > 0 || root.repeatMode === 1)
        canGoNext: root.currentOrderIndex >= 0
                   && (root.currentOrderIndex < root.playbackOrder.length - 1
                       || root.repeatMode === 1)

        shuffleEnabled: root.shuffleEnabled
        repeatMode: root.repeatMode

        canChangeOrder: root.tracks.length > 0
                        && PlayerManager.ready
                        && !PlayerManager.loading

        onPreviousRequested: root.playPrevious()
        onNextRequested: root.playNext(false)

        onShuffleRequested: {
            root.shuffleEnabled = !root.shuffleEnabled
        }
        onRepeatRequested: {
            root.repeatMode = (root.repeatMode + 1) % 3
        }
    }

    function playTrack(idx, startToPlay)
    {
        if (idx < 0 || idx >= root.tracks.length)
            return
        if (!PlayerManager.ready || PlayerManager.loading)
            return
        if (startToPlay)
            rebuildTrackOrder(idx)

        const track = root.tracks[idx]

        PlayerManager.open(
            track.fileUrl,
            {
                "title": track.title,
                "artist": track.artist,
                "coverImageUrl": track.coverImageUrl
            },
            false
        )
        musicList.currentidx = idx
        musicList.positionViewAtIndex(idx, ListView.Contain)
    }

    function rebuildTrackOrder(anchorIndex)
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
            root.playTrack(root.currentTrackIndex, false)
            return
        }
        if (index + 1 < root.playbackOrder.length) {
            root.playTrack(root.playbackOrder[index + 1], false)
            return
        }
        if (root.repeatMode === 1)
            root.playTrack(root.playbackOrder[0], false)
    }

    function playPrevious()
    {
        const index = root.currentOrderIndex

        if (index < 0 || root.playbackOrder.length === 0)
            return
        if (index > 0) {
            root.playTrack(root.playbackOrder[index - 1], false)
            return
        }
        if (root.repeatMode === 1)
            root.playTrack(root.playbackOrder[root.playbackOrder.length - 1], false)
    }

    function togglePanel(mode)
    {
        if (root.panelMode === mode) {
            root.closePanel()
            return
        }
        root.panelMode = mode
        musicPanel.forceActiveFocus()
    }

    function closePanel()
    {
        root.panelMode = ""
        playlistButton.forceActiveFocus()
    }
}