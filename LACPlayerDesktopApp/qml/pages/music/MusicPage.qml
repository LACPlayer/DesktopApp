import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QtQuick.Dialogs as Dialogs
import LACPlayerModule
import "../../components"

Rectangle {
    id: root

    color: "#1D202C"

    readonly property var tracks: MusicManager.tracks
    readonly property int currentTrackIndex:
        MusicManager.trackIndexForSource(PlayerManager.source)
    readonly property int currentOrderIndex:
        root.playbackOrder.indexOf(root.currentTrackIndex)

    property bool pageReady: false
    property bool shuffleEnabled: false
    property int repeatMode: 0
    property var playbackOrder: []
    property bool queueOpen: false

    signal queueRequested()
    onQueueRequested: root.toggleQueuePanel()

    onTracksChanged: {
        if (pageReady)
            rebuildTrackOrder(currentTrackIndex)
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
    }

    Connections {
        target: QueueManager

        function onErrorOccurred(message) {
            musicDialog.title = "Queue"
            musicDialog.text = message
            musicDialog.open()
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
        anchors.bottomMargin: 24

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
                checked: root.queueOpen

                Accessible.name: root.queueOpen ? "Close queue" : "Display queue"
                onClicked: root.queueRequested()
            }

            LACActionButton {
                id: scanButton

                Layout.preferredWidth: 130
                Layout.preferredHeight: 38
                text: "Scan Music"
                Accessible.name: "Scan Your Music Path"
                enabled: !MusicManager.scanning
                onClicked: MusicManager.scanMusic()
                Keys.onDownPressed: musicLibrary.focusList()
            }
        }

        Label {
            text: "Your Library"
            color: "#FFFFFF"
            font.family: "Arial"
            font.pixelSize: 18
            font.bold: true
        }

        RowLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.minimumHeight: 0

            spacing: root.queueOpen ? 18 : 0

            MusicLibraryView {
                id: musicLibrary

                Layout.fillWidth: true
                Layout.fillHeight: true
                Layout.minimumWidth: 0
                Layout.minimumHeight: 0

                onTrackRequested: trackId => {
                    const idx = MusicManager.trackIndexForId(trackId)

                    if (idx >= 0)
                        root.playTrack(idx, true)
                }
                onAddToQueueRequested: track => {
                    QueueManager.enqueue(track)
                }
                onTopRequested: scanButton.forceActiveFocus()
            }

            LACQueuePanel {
                id: queuePanel

                Layout.preferredWidth: 360
                Layout.minimumWidth: 360
                Layout.maximumWidth: 360
                Layout.fillHeight: true
                Layout.minimumHeight: 0

                visible: root.queueOpen

                onCloseRequested: root.closeQueuePanel()
            }
        }
    }

    LACPlaybackBar {
        id: playbackBar

        anchors.left: parent.left
        anchors.right: parent.right
        anchors.bottom: parent.bottom

        shuffleEnabled: QueueManager.shuffle
        repeatMode: QueueManager.repeatMode

        canGoPrevious:
            PlayerManager.ready && !PlayerManager.loading
            && QueueManager.hasCollection

        canGoNext:
            PlayerManager.ready && !PlayerManager.loading
            && (QueueManager.queueNumber > 0 || QueueManager.currentIndex + 1
            < QueueManager.nextUpList.length 
            || (QueueManager.repeatMode === 1 && QueueManager.nextUpList.length > 0))

        canChangeOrder:
            PlayerManager.ready && !PlayerManager.loading
            && QueueManager.hasCollection

        onPreviousRequested: QueueManager.previous()
        onNextRequested: QueueManager.next()

        onShuffleRequested: {
            QueueManager.shuffle = !QueueManager.shuffle
        }

        onRepeatRequested: {
            QueueManager.repeatMode = (QueueManager.repeatMode + 1) % 3
        }

        canAddToQueue: root.currentTrackIndex >= 0
        onAddToQueueRequested: {
            const index = root.currentTrackIndex

            if (index >= 0 && index < root.tracks.length)
                QueueManager.enqueue(root.tracks[index])
        }

        canAddToPlaylist:
            PlayerManager.hasMedia && MusicManager.userId > 0
            && root.currentTrackIndex >= 0
        onAddToPlaylistRequested: {
            const index = root.currentTrackIndex

            if (index >= 0 && index < root.tracks.length)
                musicLibrary.openPlaylistPicker(root.tracks[index].id)
        }
    }

    function playTrack(index)
    {
        if (index < 0 || index >= root.tracks.length)
            return

        const track = root.tracks[index]
        const accepted = QueueManager.playNow(track)
        if (accepted)
            musicLibrary.selectTrack(track.id)
    }

    function rebuildTrackOrder(anchorIndex)
    {
        const order = []

        for (let i = 0; i < root.tracks.length; ++i)
            order.push(i)

        if (root.shuffleEnabled) {
            for (let i = order.length - 1; i > 0; --i) {
                const j = Math.floor(Math.random() * (i + 1))
                const tmp = order[i]
                order[i] = order[j]
                order[j] = tmp
            }
            const anchorPos = order.indexOf(anchorIndex)

            if (anchorPos >= 0) {
                order.splice(anchorPos, 1)
                order.unshift(anchorIndex)
            }
        }
        root.playbackOrder = order
    }

    function toggleQueuePanel()
    {
        if (queueOpen) {
            closeQueuePanel()
            return
        }
        queueOpen = true
        queuePanel.focusList()
    }

    function closeQueuePanel()
    {
        queueOpen = false
        queueButton.forceActiveFocus()
    }
}