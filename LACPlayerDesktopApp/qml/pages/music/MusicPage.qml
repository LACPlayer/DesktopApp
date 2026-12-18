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

    signal queueRequested()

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
                Accessible.name: "Display YourQueue"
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
            color: "white"
            font.family: "Arial"
            font.pixelSize: 18
            font.bold: true
        }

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
            onTopRequested: scanButton.forceActiveFocus()
        }
    }

    LACPlaybackBar {
        id: playbackBar

        anchors.left: parent.left
        anchors.right: parent.right
        anchors.bottom: parent.bottom

        shuffleEnabled: root.shuffleEnabled
        repeatMode: root.repeatMode

    }

    function playTrack(index, rebuildOrder)
    {
        if (index < 0 || index >= root.tracks.length)
            return

        if (rebuildOrder)
            rebuildTrackOrder(index)

        const track = root.tracks[index]

        PlayerManager.open(
            track.fileUrl,
            {
                "id": track.id,
                "type": "music",
                "title": track.title,
                "artist": track.artist,
                "album": track.album,
                "coverImageUrl": track.coverImageUrl
            },
            false
        )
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
}