import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QtQuick.Dialogs as Dialogs
import LACPlayerModule
import "../../components"

Rectangle {
    id: root

    color: "#1D202C"

    signal favoriteRequested(int episodeId)
    signal playlistRequested(int episodeId)

    property var selectedPodcast: null
    property bool queueOpen: false
    property bool pageReady: false

    readonly property var episodes: selectedPodcast ? selectedPodcast.episodes : []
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
        function onPodcastsChanged()
        {
            if (!root.selectedPodcast)
                return

            const selectedId = root.selectedPodcast.id
            const podcasts = PodcastManager.podcasts

            for (let i = 0; i < podcasts.length; ++i) {
                if (podcasts[i].id === selectedId) {
                    root.selectedPodcast = podcasts[i]
                    return
                }
            }

            root.selectedPodcast = null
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
                        feedUrl.clear()
                        PodcastManager.resetPreview()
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

            ColumnLayout {
                Layout.fillWidth: true
                Layout.fillHeight: true
                Layout.minimumWidth: 0
                Layout.minimumHeight: 0

                spacing: 16

                RowLayout {
                    Layout.fillWidth: true
                    spacing: 12

                    LACActionButton {
                        id: backButton

                        Layout.preferredWidth: 80
                        Layout.preferredHeight: 34

                        text: "Back"
                        visible: root.selectedPodcast !== null

                        onClicked: root.backToLibrary()

                        Keys.onDownPressed: root.focusList()
                        Keys.onUpPressed: subscribeButton.forceActiveFocus()
                    }

                    Label {
                        Layout.fillWidth: true
                        Layout.minimumWidth: 0

                        text: root.selectedPodcast ? root.selectedPodcast.title : "Your Library"
                        textFormat: Text.PlainText
                        color: "#FFFFFF"
                        font.family: "Arial"
                        font.pixelSize: 18
                        font.bold: true
                        elide: Text.ElideRight
                    }

                    Label {
                        text: root.selectedPodcast
                            ? root.episodes.length + " episodes"
                            : PodcastManager.podcasts.length + " podcasts"

                        color: "#9FA8BD"
                        font.pixelSize: 12
                    }
                }

                RowLayout {
                    Layout.fillWidth: true
                    spacing: 12

                    visible: root.selectedPodcast !== null

                    LACIconButton {
                        id: playPodcastButton

                        iconSource: "qrc:/assets/icons/play.png"
                        hint: "Play episodes"
                        primary: true
                        enabled: root.canStartPlayback && root.episodes.length > 0

                        Accessible.name: root.selectedPodcast
                            ? "Play " + root.selectedPodcast.title : "Play episodes"

                        onClicked: root.playFrom(0)

                        Keys.onDownPressed: root.focusList()
                        Keys.onUpPressed: backButton.forceActiveFocus()
                    }

                    Label {
                        Layout.fillWidth: true
                        Layout.minimumWidth: 0

                        text: root.selectedPodcast
                            ? root.selectedPodcast.author || "Unknown author" : ""

                        textFormat: Text.PlainText
                        color: "#9FA8BD"
                        font.pixelSize: 12
                        elide: Text.ElideRight
                    }
                }

                Item {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    Layout.minimumHeight: 0

                    LACGridView {
                        id: podcastGrid

                        anchors.fill: parent

                        visible: root.selectedPodcast === null
                        model: PodcastManager.podcasts
                        onPodcastRequested: podcast => {
                            root.selectedPodcast = podcast
                            Qt.callLater(function() {root.focusList()})
                        }
                    }

                    LACTrackList {
                        id: episodeList

                        anchors.fill: parent

                        visible: root.selectedPodcast !== null
                        model: root.episodes
                        actionsVisible: true
                        actionsEnabled: true
                        playbackEnabled: root.canStartPlayback

                        onTrackRequested: episodeId => {
                            root.playFrom(episodeList.currentIndex)
                        }

                        onFavoriteRequested: episodeId => {
                            root.favoriteRequested(episodeId)
                        }

                        onPlaylistRequested: episodeId => {
                            root.playlistRequested(episodeId)
                        }

                        onAddToQueueRequested: episode => {
                            root.addEpisodeToQueue(episode)
                        }

                        onBackRequested: root.backToLibrary()

                        onTopRequested: {
                            if (playPodcastButton.enabled)
                                playPodcastButton.forceActiveFocus()
                            else
                                backButton.forceActiveFocus()
                        }
                    }

                    Label {
                        anchors.centerIn: parent
                        width: parent.width

                        visible: root.selectedPodcast
                            ? root.episodes.length === 0
                            : PodcastManager.podcasts.length === 0

                        text: root.selectedPodcast
                            ? "No episodes available."
                            : "Your podcast library is empty.\nSubscribe to a podcast to get started."

                        color: "#9FA8BD"
                        font.family: "Arial"
                        font.pixelSize: 13
                        wrapMode: Text.WordWrap
                        horizontalAlignment: Text.AlignHCenter
                    }
                }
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

        canGoNext: root.canStartPlayback 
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
        onAddToQueueRequested: QueueManager.enqueue(PlayerManager.metadata)
    }

    Dialog {
        id: subscribeDialog

        parent: Overlay.overlay
        anchors.centerIn: parent

        width: Math.min(560, parent.width - 32)
        height: Math.min(620, parent.height - 32)

        modal: true
        padding: 20
        title: "Subscribe to Podcast"

        background: Rectangle {
            color: "#1D202C"
            radius: 12
            border.width: 1
            border.color: "#353B4F"
        }

        header: Label {
            text: subscribeDialog.title
            padding: 20

            color: "#FFFFFF"
            font.family: "Arial"
            font.pixelSize: 20
            font.bold: true
        }

        contentItem: ColumnLayout {
            spacing: 14

            Label {
                Layout.fillWidth: true

                text: "Enter the RSS feed URL."
                color: "#9FA8BD"
                font.pixelSize: 13
            }

            RowLayout {
                Layout.fillWidth: true
                spacing: 8

                LACTextField {
                    id: feedUrl

                    Layout.fillWidth: true
                    Layout.minimumWidth: 0

                    Layout.preferredHeight: implicitHeight
                    Layout.alignment: Qt.AlignVCenter

                    placeholderText: "https://example.com/feed.xml"
                    enabled: !PodcastManager.busy
                    selectByMouse: true

                    onTextEdited: PodcastManager.resetPreview()

                    onAccepted: {
                        PodcastManager.checkFeed(text)
                    }
                }

                LACActionButton {
                    Layout.preferredWidth: 110
                    Layout.minimumHeight: feedUrl.implicitHeight
                    Layout.preferredHeight: feedUrl.implicitHeight
                    Layout.maximumHeight: feedUrl.implicitHeight
                    Layout.alignment: Qt.AlignVCenter
                    text: "Check Feed"
                    enabled: !PodcastManager.busy

                    onClicked: PodcastManager.checkFeed(feedUrl.text)
                }
            }

            Label {
                Layout.fillWidth: true

                text: PodcastManager.status
                textFormat: Text.PlainText
                color: "#C7C9D3"
                wrapMode: Text.WordWrap
            }

            LACScrollView {
                id: previewScroll

                Layout.minimumHeight: 0
                padding: 0
                rightPadding: 12

                contentHeight: previewColumn.implicitHeight

                ColumnLayout {
                    id: previewColumn

                    width: previewScroll.availableWidth
                    spacing: 12

                    ColumnLayout {
                        Layout.fillWidth: true
                        spacing: 4

                        Label {
                            Layout.fillWidth: true

                            text: PodcastManager.preview.title || "Podcast title"
                            textFormat: Text.PlainText
                            color: "#FFFFFF"
                            font.pixelSize: 18
                            font.bold: true
                            wrapMode: Text.WordWrap
                        }

                        Label {
                            Layout.fillWidth: true

                            text: (PodcastManager.preview.episodeCount || 0) + " episodes found"
                            color: "#9FA8BD"
                            font.pixelSize: 12
                            wrapMode: Text.WordWrap
                        }
                    }

                    Label {
                        Layout.fillWidth: true

                        text: PodcastManager.preview.author || ""
                        visible: text.length > 0
                        textFormat: Text.PlainText
                        color: "#9FA8BD"
                        wrapMode: Text.WordWrap
                    }

                    Label {
                        Layout.fillWidth: true

                        text: PodcastManager.preview.description || ""
                        visible: text.length > 0
                        textFormat: Text.PlainText
                        color: "#C7C9D3"
                        wrapMode: Text.WordWrap
                    }
                }
            }

            RowLayout {
                Layout.fillWidth: true
                spacing: 12

                Item {
                    Layout.fillWidth: true
                }

                LACActionButton {
                    text: "Cancel"
                    onClicked: subscribeDialog.close()
                }

                LACActionButton {
                    text: "Subscribe"
                    enabled: PodcastManager.canSubscribe && !PodcastManager.busy
                    onClicked: PodcastManager.subscribePreview()
                }
            }
        }
    }

    function showError(message)
    {
        errorDialog.text = message
        errorDialog.open()
    }

    function focusList()
    {
        const list = root.selectedPodcast ? episodeList : podcastGrid

        if (list.count > 0 && list.currentIndex < 0)
            list.currentIndex = 0

        list.forceActiveFocus()
    }

    function backToLibrary()
    {
        root.selectedPodcast = null
        Qt.callLater(function() { root.focusList() })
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
        if (!episode || !episode.playable) {
            root.showError("This episode has no valid audio source.")
            return
        }
        QueueManager.enqueue(episode)
    }

    function playFrom(index)
    {
        if (!root.canStartPlayback || index < 0 || index >= root.episodes.length)
            return

        const episode = root.episodes[index]

        if (!episode.playable) {
            root.showError("This episode has no valid audio source.")
            return
        }

        const nextEpisodes = []

        for (let i = index; i < root.episodes.length; ++i) {
            if (root.episodes[i].playable)
                nextEpisodes.push(root.episodes[i])
        }

        if (QueueManager.enqueueAndPlay(nextEpisodes)) {
            QueueManager.shuffle = false

            episodeList.currentIndex = index
            episodeList.positionViewAtIndex(index, ListView.Contain)
        }
    }
}