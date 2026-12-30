import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import LACPlayerModule
import "../../components"

ColumnLayout {
    id: library

    signal playRequested(var episodes, int startIndex)
    signal addToQueueRequested(var episode)
    signal topRequested()

    property string viewMode: "all"
    property int selectedPodcastId: -1
    property int selectedEpisodeId: -1
    property bool playbackEnabled: PlayerManager.ready && !PlayerManager.loading

    readonly property var selectedPodcast: findPodcast(selectedPodcastId, PodcastManager.podcasts)
    readonly property bool showingGrid: viewMode === "all" && selectedPodcast === null
    readonly property var displayedEpisodes: viewMode === "downloaded"
        ? PodcastManager.downloadedEpisodes
            : selectedPodcast ? selectedPodcast.episodes : []
    readonly property int downloadableCount:
        countDownloadable(displayedEpisodes, PodcastManager.downloadStates)

    spacing: 14

    Connections {
        target: PodcastManager

        function onPodcastsChanged()
        {
            if (library.selectedPodcastId >= 0 
                && library.selectedPodcast === null) library.selectedPodcastId = -1
            const id = library.selectedEpisodeId

            Qt.callLater(function() {
                if (id >= 0)
                    episodeList.selectTrack(id)
            })
        }
    }

    RowLayout {
        Layout.fillWidth: true
        spacing: 8

        LACActionButton {
            id: allTab

            Layout.preferredWidth: 88
            Layout.preferredHeight: 34
            text: "All"
            checked: library.viewMode === "all"
            radius: 17
            backgroundColor: allTab.down ? "#616777"
                : allTab.checked ? "#757E93"
                : allTab.hovered || allTab.visualFocus ? "#414656"
                : "#2B2D42"

            onClicked: library.changeView("all")

            Keys.onLeftPressed: downloadedTab.forceActiveFocus()
            Keys.onRightPressed: downloadedTab.forceActiveFocus()
            Keys.onDownPressed: library.focusList()
            Keys.onUpPressed: library.topRequested()
        }

        LACActionButton {
            id: downloadedTab

            Layout.preferredWidth: 120
            Layout.preferredHeight: 34
            text: "Downloaded"
            checked: library.viewMode === "downloaded"
            radius: 17
            backgroundColor: downloadedTab.down ? "#616777"
                : downloadedTab.checked ? "#757E93"
                : downloadedTab.hovered || downloadedTab.visualFocus ? "#414656"
                : "#2B2D42"

            onClicked: library.changeView("downloaded")

            Keys.onLeftPressed: allTab.forceActiveFocus()
            Keys.onRightPressed: allTab.forceActiveFocus()
            Keys.onDownPressed: library.focusList()
            Keys.onUpPressed: library.topRequested()
        }

        Item {
            Layout.fillWidth: true
        }
    }

    RowLayout {
        Layout.fillWidth: true
        spacing: 12
        Label {
            Layout.fillWidth: true
            Layout.minimumWidth: 0

            text: library.viewMode === "downloaded"
                ? "Downloaded episodes"
                : library.selectedPodcast ? library.selectedPodcast.title : "Your Library"

            textFormat: Text.PlainText
            color: "#FFFFFF"
            font.pixelSize: 18
            font.bold: true
            elide: Text.ElideRight
        }

        Label {
            text: library.showingGrid
                ? PodcastManager.podcasts.length + " podcasts"
                : library.displayedEpisodes.length + " episodes"
            color: "#9FA8BD"
            font.pixelSize: 12
        }
    }

    RowLayout {
        Layout.fillWidth: true

        visible: !library.showingGrid
        spacing: 12

        LACIconButton {
            id: playButton

            iconSource: "qrc:/assets/icons/play.png"
            hint: "Play episodes"
            Accessible.name: "Play episodes"
            primary: true
            enabled: library.playbackEnabled && library.displayedEpisodes.length > 0

            onClicked: library.playRequested(library.displayedEpisodes, 0)

            Keys.onRightPressed: {
                if (downloadAllButton.visible && downloadAllButton.enabled)
                    downloadAllButton.forceActiveFocus()
            }
            Keys.onDownPressed: library.focusList()
            Keys.onUpPressed: library.focusCategory()
        }

        LACIconButton {
            id: downloadAllButton

            iconSource: "qrc:/assets/icons/darkDownload.png"
            hint: "Download podcast"
            Accessible.name: "Download all episodes of this podcast"
            enabled: library.downloadableCount > 0
            primary: true
            visible: library.viewMode === "all" && library.selectedPodcast !== null

            onClicked: PodcastManager.downloadPodcast(library.selectedPodcastId)

            Keys.onLeftPressed: playButton.forceActiveFocus()
            Keys.onDownPressed: library.focusList()
            Keys.onUpPressed: library.focusCategory()
        }

        Label {
            Layout.fillWidth: true
            Layout.minimumWidth: 0

            text: library.selectedPodcast
                ? library.selectedPodcast.author || "Unknown author" : "Available offline"
            textFormat: Text.PlainText
            color: "#9FA8BD"
            elide: Text.ElideRight
        }
    }

    RowLayout {
        Layout.fillWidth: true
        visible: PodcastManager.pendingDownloads > 0
        Label {
            Layout.fillWidth: true
            text: PodcastManager.pendingDownloads + " download(s) remaining"
            color: "#C7C9D3"
            wrapMode: Text.WordWrap
        }

        LACActionButton {
            Layout.preferredWidth: 160
            Layout.preferredHeight: 34
            text: "Cancel downloads"

            onClicked: PodcastManager.cancelDownloads()
        }
    }

    Item {
        Layout.fillWidth: true
        Layout.fillHeight: true
        Layout.minimumHeight: 0

        LACGridView {
            id: podcastGrid

            anchors.fill: parent

            visible: library.showingGrid
            model: PodcastManager.podcasts

            onPodcastRequested: podcast => {
                library.selectedEpisodeId = -1
                library.selectedPodcastId = podcast.id

                Qt.callLater(library.focusList)
            }

            onUnsubscribeRequested: podcastId => {
                if (PodcastManager.unsubscribe(podcastId))
                    Qt.callLater(library.focusList)
            }

            Keys.onEscapePressed: library.focusCategory()
            Keys.onUpPressed: event => {
                const columns = Math.max(1, Math.floor(width / cellWidth))

                if (currentIndex < columns)
                    library.focusCategory()
                else
                    event.accepted = false
            }
        }

        LACTrackList {
            id: episodeList

            anchors.fill: parent

            visible: !library.showingGrid
            model: library.displayedEpisodes

            actionsVisible: true
            favoriteVisible: false
            playlistVisible: false
            downloadVisible: true

            downloadStates: PodcastManager.downloadStates
            playbackEnabled: library.playbackEnabled

            onCurrentIndexChanged: {
                if (currentIndex >= 0 && currentIndex < count)
                    library.selectedEpisodeId = model[currentIndex].id
            }

            onTrackRequested: episodeId => {
                for (let i = 0; i < library.displayedEpisodes.length; ++i) {
                    if (library.displayedEpisodes[i].id === episodeId) {
                        library.playRequested(library.displayedEpisodes, i)
                        return
                    }
                }
            }

            onDownloadRequested: episodeId => {
                PodcastManager.downloadEpisode(episodeId)
            }

            onAddToQueueRequested: episode => {
                library.addToQueueRequested(episode)
            }

            onBackRequested: {
                if (library.viewMode === "all")
                    library.backToGrid()
                else
                    library.focusCategory()
            }

            onTopRequested: {
                if (playButton.enabled)
                    playButton.forceActiveFocus()
                else
                    library.focusCategory()
            }

            onRemoveDownloadRequested: episodeId => {
                PodcastManager.removeDownload(episodeId)
            }
        }

        Label {
            anchors.centerIn: parent
            width: parent.width

            visible: library.showingGrid ? podcastGrid.count === 0 : episodeList.count === 0

            text: library.showingGrid
                ? "Your podcast library is empty.\nSubscribe to a podcast to get started."
                : library.viewMode === "downloaded"
                    ? "No downloaded episodes yet.\nDownload an episode from All to listen offline."
                    : "No episodes available."

            color: "#9FA8BD"
            wrapMode: Text.WordWrap
            horizontalAlignment: Text.AlignHCenter
        }
    }

    function findPodcast(id, podcasts)
    {
        for (let i = 0; i < podcasts.length; ++i) {
            if (podcasts[i].id === id)
                return podcasts[i]
        }

        return null
    }

    function countDownloadable(episodes, states)
    {
        let count = 0

        for (let i = 0; i < episodes.length; ++i) {
            const episode = episodes[i]
            const state = states[String(episode.id)] || ({})

            if (episode.downloadable
                && !episode.isDownloaded
                && state.state !== "queued"
                && state.state !== "downloading")
                ++count
        }

        return count
    }

    function changeView(mode)
    {
        selectedEpisodeId = -1
        selectedPodcastId = -1
        viewMode = mode

        PodcastManager.refreshPodcasts()
    }

    function backToGrid()
    {
        selectedEpisodeId = -1
        selectedPodcastId = -1

        Qt.callLater(focusList)
    }

    function focusCategory()
    {
        if (viewMode === "downloaded")
            downloadedTab.forceActiveFocus()
        else
            allTab.forceActiveFocus()
    }

    function focusList()
    {
        const list = showingGrid ? podcastGrid : episodeList

        if (list.count > 0 && list.currentIndex < 0)
            list.currentIndex = 0

        list.forceActiveFocus()
    }

    function selectEpisode(id)
    {
        episodeList.selectTrack(id)
    }
}