import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import LACPlayerModule
import "../../components"

ColumnLayout {
    id: library

    signal trackRequested(int trackId)
    signal topRequested()
    signal addToQueueRequested(var track)

    readonly property bool showingGroups:
        MusicManager.viewMode !== "all" && !MusicManager.hasSelection
    readonly property var groups: MusicManager.viewMode === "album"
                                 ? MusicManager.albums
                                 : MusicManager.viewMode === "artist"
                                 ? MusicManager.artists
                                 : MusicManager.playlistGroups
    property int pendingTrackId: -1
    spacing: 14

    RowLayout {
        Layout.fillWidth: true
        spacing: 8

        Repeater {
            id: tabs

            model: [
                { label: "All", key: "all" },
                { label: "Album", key: "album" },
                { label: "Artist", key: "artist" },
                { label: "Playlist", key: "playlist" }
            ]

            delegate: LACActionButton {
                id: tab

                required property var modelData
                required property int index
                readonly property bool selected: MusicManager.viewMode === modelData.key

                text: modelData.label
                checked: selected
                radius: 17
                backgroundColor: tab.down ? "#616777" : tab.selected ? "#757E93"
                           : tab.hovered || tab.visualFocus ? "#414656" : "#2B2D42"
                Layout.preferredWidth: 88
                Layout.preferredHeight: 34

                onClicked: MusicManager.setViewMode(modelData.key)
                Keys.onDownPressed: library.focusList()
                Keys.onUpPressed: library.topRequested()
                Keys.onLeftPressed: tabs.itemAt((index + tabs.count - 1) % tabs.count).forceActiveFocus()
                Keys.onRightPressed: tabs.itemAt((index + 1) % tabs.count).forceActiveFocus()
            }
        }

        Item { Layout.fillWidth: true }

        LACActionButton {
            Layout.preferredWidth: 38
            Layout.preferredHeight: 34
            text: "+"
            visible: MusicManager.viewMode === "playlist"
            Accessible.name: "Create New playlist"
            onClicked: library.openCreation(false)
        }
    }

    ColumnLayout {
        id: collectionHeader

        Layout.fillWidth: true
        spacing: 12

        RowLayout {
            Layout.fillWidth: true
            spacing: 12

            Label {
                Layout.fillWidth: true
                Layout.minimumWidth: 0

                text: MusicManager.hasSelection
                    ? MusicManager.selectionTitle
                    : MusicManager.viewMode === "album" ? "Albums"
                    : MusicManager.viewMode === "artist" ? "Artists"
                    : MusicManager.viewMode === "playlist" ? "Playlists"
                    : "All tracks"

                color: "#C7C9D3"
                font.bold: true
                elide: Text.ElideRight
            }

            Label {
                id: collectionCount

                text: library.showingGroups
                    ? library.groups.length + " collections"
                    : MusicManager.displayedTracks.length + " tracks"

                color: "#757E93"
                font.pixelSize: 12
            }
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: 12
            visible: MusicManager.hasSelection

            LACIconButton {
                id: playCollectionButton

                iconSource: "qrc:/assets/icons/play.png"
                hint: "Play collection"
                primary: true

                enabled: MusicManager.displayedTracks.length > 0
                        && PlayerManager.ready
                        && !PlayerManager.loading

                Accessible.name: "Play " + MusicManager.selectionTitle

                onClicked: library.playCollection(false)

                Keys.onDownPressed: library.focusList()
                Keys.onUpPressed: library.focusCategory()
            }
            
            LACIconButton {
                iconSource: "qrc:/assets/icons/shuffle.png"
                hint: "Shuffle and play collection"

                enabled: MusicManager.displayedTracks.length > 0
                        && PlayerManager.ready
                        && !PlayerManager.loading

                Accessible.name: "Shuffle and play " + MusicManager.selectionTitle

                onClicked: library.playCollection(true)
            }

            LACIconButton {
                iconSource: "qrc:/assets/icons/addToQueue.png"
                hint: "Add collection to queue"
                enabled: MusicManager.displayedTracks.length > 0
                Accessible.name: "Add " + MusicManager.selectionTitle + " to queue"

                onClicked: library.addCollectionToQueue()
            }
            
            Item {
                Layout.fillWidth: true
            }
        }
    } 

    Item {
        Layout.fillWidth: true
        Layout.fillHeight: true

        LACTrackList {
            id: tracks

            anchors.fill: parent
            visible: !library.showingGroups
            model: MusicManager.displayedTracks
            onTrackRequested: trackId => library.trackRequested(trackId)
            onFavoriteRequested: trackId => MusicManager.toggleFavorite(trackId)
            onPlaylistRequested: trackId => library.openPlaylistPicker(trackId)
            onAddToQueueRequested: track => library.addToQueueRequested(track)
            onTopRequested: library.focusCategory()
            onBackRequested: {
                if (MusicManager.hasSelection) {
                    MusicManager.backToGroups()
                    library.focusList()
                } else {
                    library.focusCategory()
                }
            }
        }

        LACCollectionList {
            id: collections

            anchors.fill: parent
            visible: library.showingGroups
            model: library.groups
            onTopRequested: library.focusCategory()
            onGroupRequested: group => {
                if (MusicManager.viewMode === "album")
                    MusicManager.openAlbum(group.key)
                else if (MusicManager.viewMode === "artist")
                    MusicManager.openArtist(group.key)
                else
                    MusicManager.openPlaylist(group.playlistId)
                library.focusList()
            }
        }

        Label {
            anchors.centerIn: parent
            width: parent.width
            visible: library.showingGroups ? collections.count === 0 : tracks.count === 0
            text: MusicManager.scanning ? "Scanning your music sources…"
                  : MusicManager.hasSelection ? "No tracks in this collection."
                  : "Your music library is empty."
            color: "#9FA8BD"
            wrapMode: Text.WordWrap
            horizontalAlignment: Text.AlignHCenter
        }
    }

    LACPlaylistDialog {
        id: createNewPlaylistDialog

        property bool returnToPicker: false
        existingNames: {
            const names = []
            for (let i = 0; i < MusicManager.playlistGroups.length; ++i) {
                const title = MusicManager.playlistGroups[i].title
                if (title)
                    names.push(title)
            }
            return names
        }
        onNameSubmitted: name => {
            if (!MusicManager.createPlaylist(name)) {
                validationError = "Could not create playlist."
                return
            }
            createNewPlaylistDialog.accept()
            if (createNewPlaylistDialog.returnToPicker) {
                createNewPlaylistDialog.returnToPicker = false
                addToPlaylistDialog.open()
            }
        }
        onRejected: {
            const shouldReopen = createNewPlaylistDialog.returnToPicker
            createNewPlaylistDialog.returnToPicker = false
            if (shouldReopen)
                addToPlaylistDialog.open()
        }
    }

    LACAddToPlaylistDialog {
        id: addToPlaylistDialog

        playlists: MusicManager.playlistGroups
        onPlaylistSelected: playlistId => {
            if (MusicManager.addToPlaylist(playlistId, library.pendingTrackId))
                addToPlaylistDialog.close()
        }

        onNewPlaylistRequested: {
            addToPlaylistDialog.close()
            library.openCreation(true)
        }
    }

    Connections {
        target: AuthManager

        function onCurrentUserIdChanged()
        {
            library.pendingTrackId = -1
            createNewPlaylistDialog.returnToPicker = false
            createNewPlaylistDialog.close()
            addToPlaylistDialog.close()
        }
    }

    function focusCategory()
    {
        const index = ["all", "album", "artist", "playlist"].indexOf(MusicManager.viewMode)
        tabs.itemAt(Math.max(0, index)).forceActiveFocus()
    }

    function focusList()
    {
        const list = showingGroups ? collections : tracks
        if (list.count > 0 && list.currentIndex < 0)
            list.currentIndex = 0
        list.forceActiveFocus()
    }

    function selectTrack(trackId)
    {
        tracks.selectTrack(trackId)
    }

    function openCreation(returnToPicker)
    {
        createNewPlaylistDialog.returnToPicker = returnToPicker
        createNewPlaylistDialog.open()
    }
    function openPlaylistPicker(trackId)
    {
        if (MusicManager.userId <= 0 || MusicManager.trackIndexForId(trackId) < 0)
            return
        library.pendingTrackId = trackId
        addToPlaylistDialog.open()
    }
    function addCollectionToQueue()
    {
        if (!MusicManager.hasSelection)
            return

        const collectionTracks = MusicManager.displayedTracks.slice()

        for (let i = 0; i < collectionTracks.length; ++i) {
            if (!QueueManager.enqueue(collectionTracks[i]))
                return
        }
    }

    function playCollection(shuffled = false)
    {
        if (!MusicManager.hasSelection || !PlayerManager.ready || PlayerManager.loading)
            return

        const collectionTracks = MusicManager.displayedTracks
        if (collectionTracks.length === 0)
            return

        if (!QueueManager.enqueueAndPlay(collectionTracks))
            return
        QueueManager.shuffle = Boolean(shuffled)
        library.selectTrack(collectionTracks[0].id)
    }
}