import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QtQuick.Dialogs as Dialogs
import LACPlayerModule
import "../../components"

Rectangle {
    id: root

    color: "#1D202C"
    property bool queueOpen: false
    property bool pageReady: false

    readonly property bool canStartPlayback: PlayerManager.ready && !PlayerManager.loading

    Component.onCompleted: {
        pageReady = true
        PodcastManager.refreshPodcasts()
    }

    onVisibleChanged: {
        if (pageReady && visible)
            PodcastManager.refreshPodcasts()
    }

    Connections {
        target: PodcastManager

        function onErrorOccurred(message)
        {
            root.showError(message)
        }

        function onSubscriptionSucceeded()
        {
            subscribeDialog.close()
        }
    }

    Connections {
        target: PlayerManager

        function onErrorOccurred(message)
        {
            if (root.visible)
                root.showError(message)
        }
    }

    Connections {
        target: QueueManager

        function onErrorOccurred(message)
        {
            if (root.visible)
                root.showError(message)
        }
    }

    Dialogs.MessageDialog {
        id: errorDialog

        title: "Podcasts"
        buttons: Dialogs.MessageDialog.Ok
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
                text: "Podcasts"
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

                onClicked: root.toggleQueuePanel()
            }

            LACActionButton {
                id: subscribeButton

                Layout.preferredWidth: 190
                Layout.preferredHeight: 38
                text: "Subscribe to Podcast"

                onClicked: {
                    if (!PodcastManager.busy) {
                        subscribeDialog.resetInput()
                    }
                    subscribeDialog.open()
                }
                Keys.onDownPressed: root.focusList()
            }
        }

        RowLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.minimumHeight: 0

            spacing: root.queueOpen ? 18 : 0

            PodcastLibraryView {
                id: podcastLibrary

                Layout.fillWidth: true
                Layout.fillHeight: true
                Layout.minimumWidth: 0
                Layout.minimumHeight: 0

                onPlayRequested: (episodes, index) => {
                    root.playFrom(episodes, index)
                }

                onAddToQueueRequested: episode => {
                    root.addEpisodeToQueue(episode)
                }

                onTopRequested: subscribeButton.forceActiveFocus()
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

        canGoPrevious: root.canStartPlayback && QueueManager.hasCollection
        canGoNext:
            root.canStartPlayback
            && (QueueManager.queueNumber > 0 
                || QueueManager.currentIndex + 1 < QueueManager.nextUpList.length
                || (QueueManager.repeatMode === 1 && QueueManager.nextUpList.length > 0))
        canChangeOrder: root.canStartPlayback && QueueManager.hasCollection
        onPreviousRequested: QueueManager.previous()
        onNextRequested: QueueManager.next()
        onShuffleRequested: QueueManager.shuffle = !QueueManager.shuffle
        onRepeatRequested: QueueManager.repeatMode = (QueueManager.repeatMode + 1) % 3

        canAddToPlaylist: false
        canAddToQueue: PlayerManager.hasMedia && PlayerManager.metadata.type === "podcast"
        onAddToQueueRequested: root.addEpisodeToQueue(PlayerManager.metadata)
    }

    SubscribeDialog {
        id: subscribeDialog

        parent: Overlay.overlay
        anchors.centerIn: parent
        width: Math.min(560, parent.width - 32)
        height: Math.min(620, parent.height - 32)
    }

    function showError(message)
    {
        errorDialog.text = message
        errorDialog.open()
    }

    function focusList()
    {
        podcastLibrary.focusList()
    }

    function toggleQueuePanel()
    {
        if (root.queueOpen) {
            root.closeQueuePanel()
            return
        }
        root.queueOpen = true
        queuePanel.focusList()
    }

    function closeQueuePanel()
    {
        root.queueOpen = false
        queueButton.forceActiveFocus()
    }

    function addEpisodeToQueue(episode)
    {
        const current = PodcastManager.episodeForId(episode.id)

        if (!current || !current.playable) {
            root.showError("This episode has no valid audio source.")
            return
        }
        QueueManager.enqueue(current)
    }

    function playFrom(episodes, index)
    {
        if (!root.canStartPlayback || index < 0 || index >= episodes.length)
            return

        const first = PodcastManager.episodeForId(episodes[index].id)

        if (!first || !first.playable) {
            root.showError("This episode has no valid audio source.")
            return
        }

        const nextEpisodes = []

        for (let i = index; i < episodes.length; ++i) {
            const episode = PodcastManager.episodeForId(episodes[i].id)

            if (episode && episode.playable)
                nextEpisodes.push(episode)
        }

        if (QueueManager.enqueueAndPlay(nextEpisodes)) {
            QueueManager.shuffle = false
            podcastLibrary.selectEpisode(first.id)
        }
    }
}