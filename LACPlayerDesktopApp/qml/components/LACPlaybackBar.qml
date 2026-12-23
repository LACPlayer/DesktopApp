import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import LACPlayerModule

Rectangle {
    id: bar

    property bool canGoPrevious: false
    property bool canGoNext: false
    property bool shuffleEnabled: false
    property bool canChangeOrder: false
    property int repeatMode: 0
    property bool canAddToQueue: false
    property bool canAddToPlaylist: false
    property real volumeBeforeMute: 0.7

    signal shuffleRequested()
    signal repeatRequested()
    signal previousRequested()
    signal nextRequested()
    signal addToQueueRequested()
    signal addToPlaylistRequested()

    readonly property string trackTitle:
        PlayerManager.hasMedia ? PlayerManager.title : "No track selected"
    readonly property string trackArtist:
        PlayerManager.hasMedia ? (PlayerManager.artist || "Unknown artist") : "Select a track"
    readonly property url coverSource: PlayerManager.cover
    readonly property string elapsedText:
        formatTime(positionSlider.pressed ? positionSlider.value : PlayerManager.position)
    readonly property string durationText: formatTime(PlayerManager.duration)
    readonly property string lyricsText:
        PlayerManager.hasMedia && PlayerManager.metadata.type === "music"
        ? String(PlayerManager.metadata.lyrics || "").trim() : ""
    


    implicitHeight: 112
    color: "#191C27"

    Rectangle {
        anchors.top: parent.top
        width: parent.width
        height: 1
        color: "#353B4F"
    }

    RowLayout {
        anchors.left: parent.left
        anchors.leftMargin: 18
        anchors.verticalCenter: parent.verticalCenter
        width: Math.max(0, Math.min(280, (bar.width - centerPanel.width) / 2 - 36))
        spacing: 10

        Rectangle {
            Layout.preferredWidth: 48
            Layout.preferredHeight: 48
            radius: 6
            color: "#2B3042"
            clip: true

            Image {
                id: cover
                anchors.fill: parent
                source: bar.coverSource
                sourceSize.width: 128
                sourceSize.height: 128
                asynchronous: true
                fillMode: Image.PreserveAspectCrop
                visible: status === Image.Ready
            }
            LACIconButton {
                anchors.centerIn: parent
                iconSource: "qrc:/assets/icons/music.png"
                enabled: false
                visible: cover.status !== Image.Ready
                Accessible.ignored: true
            }
        }

        ColumnLayout {
            Layout.fillWidth: true
            Layout.minimumWidth: 30
            spacing: 5
            Text {
                Layout.fillWidth: true
                text: bar.trackTitle
                color: "#FFFFFF"
                font.family: "Arial"
                font.pixelSize: 13
                font.bold: true
                elide: Text.ElideRight
            }
            Text {
                Layout.fillWidth: true
                text: bar.trackArtist
                color: "#9FA8BD"
                font.family: "Arial"
                font.pixelSize: 11
                elide: Text.ElideRight
            }
        }

    }

    ColumnLayout {
        id: centerPanel
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.verticalCenter: parent.verticalCenter
        width: Math.min(560, Math.max(304, bar.width * 0.46))
        spacing: 10

        RowLayout {
            Layout.alignment: Qt.AlignHCenter
            Layout.fillWidth: false
            spacing: centerPanel.width >= 380 ? 24 : 14
            LACIconButton {
                iconSource: "qrc:/assets/icons/shuffle.png"
                hint: bar.shuffleEnabled ? "Disable shuffle" : "Enable shuffle"
                enabled: bar.canChangeOrder
                onClicked: bar.shuffleRequested()

                Rectangle {
                    anchors.horizontalCenter: parent.horizontalCenter
                    anchors.bottom: parent.bottom
                    width: 4
                    height: 4
                    radius: 2
                    color: "#C2CEFF"
                    visible: bar.shuffleEnabled
                }
            }
            LACIconButton {
                iconSource: "qrc:/assets/icons/previousTrack.png"
                hint: "Previous track"
                enabled: bar.canGoPrevious && PlayerManager.ready && !PlayerManager.loading

                onClicked: bar.previousRequested()
            }
            LACIconButton {
                iconSource: PlayerManager.playing ? "qrc:/assets/icons/pause.png" : "qrc:/assets/icons/play.png"
                hint: PlayerManager.playing ? "Pause" : "Play"
                primary: true
                enabled: PlayerManager.ready && PlayerManager.hasMedia && !PlayerManager.loading
                onClicked: QueueManager.togglePlayback()
            }
            LACIconButton {
                iconSource: "qrc:/assets/icons/nextTrack.png"
                hint: "Next track"
                enabled: bar.canGoNext && PlayerManager.ready && !PlayerManager.loading

                onClicked: bar.nextRequested()
            }
            LACIconButton {
                iconSource: "qrc:/assets/icons/repeat.png"
                hint: bar.repeatMode === 0 ? "Repeat: off"
                    : bar.repeatMode === 1 ? "Repeat: all"
                    : "Repeat: one"

                enabled: bar.canChangeOrder
                onClicked: bar.repeatRequested()

                Rectangle {
                    anchors.horizontalCenter: parent.horizontalCenter
                    anchors.bottom: parent.bottom
                    width: 4
                    height: 4
                    radius: 2
                    color: "#C2CEFF"
                    visible: bar.repeatMode !== 0
                }

                Text {
                    anchors.top: parent.top
                    anchors.right: parent.right
                    text: "1"
                    color: "#C2CEFF"
                    font.pixelSize: 10
                    font.bold: true
                    visible: bar.repeatMode === 2
                }
            }
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: 6
            Text {
                Layout.preferredWidth: 42
                Layout.minimumWidth: 42
                Layout.maximumWidth: 42
                horizontalAlignment: Text.AlignHCenter
                text: bar.elapsedText
                color: "#9FA8BD"
                font.family: "Arial"
                font.pixelSize: 10
            }
            LACSlider {
                id: positionSlider

                Layout.fillWidth: true

                from: 0
                to: Math.max(1, PlayerManager.duration)
                stepSize: 1000
                live: true

                enabled: PlayerManager.ready && PlayerManager.seekable && !PlayerManager.loading && PlayerManager.duration > 0
                Accessible.name: "Playback position"
                onMoved: PlayerManager.seek(Math.round(value))

                Binding {
                    target: positionSlider
                    property: "value"
                    value: PlayerManager.position
                    when: !positionSlider.pressed
                    restoreMode: Binding.RestoreNone
                }
            }
            Text {
                Layout.preferredWidth: 42
                Layout.minimumWidth: 42
                Layout.maximumWidth: 42
                horizontalAlignment: Text.AlignHCenter
                text: bar.durationText
                color: "#9FA8BD"
                font.family: "Arial"
                font.pixelSize: 10
            }
        }
    }

    ColumnLayout {
        anchors.right: parent.right
        anchors.rightMargin: 18
        anchors.verticalCenter: parent.verticalCenter
        width: Math.max(0, Math.min(180, (bar.width - centerPanel.width) / 2 - 36))
        spacing: 8

        RowLayout {
            Layout.alignment: Qt.AlignRight
            Layout.fillWidth: false
            spacing: 9
            LACIconButton {
                iconSource: "qrc:/assets/icons/addToPlaylist.png"
                hint: "Add to playlist"
                enabled: bar.canAddToPlaylist

                onClicked: bar.addToPlaylistRequested()
            }
            LACIconButton {
                iconSource: "qrc:/assets/icons/addToQueue.png"
                hint: "Add to queue"
                enabled: bar.canAddToQueue

                onClicked: bar.addToQueueRequested()
            }
            LACIconButton {
                id: lyricsButton

                iconSource: "qrc:/assets/icons/mic.png"
                hint: bar.lyricsText.length > 0 ? "Lyrics" : "No lyrics available"
                enabled: bar.lyricsText.length > 0
                opacity: enabled ? 1 : 0.4
                Accessible.name: "Lyrics"

                onClicked: lyricsDialog.open()
            }
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: 4

            LACIconButton {
                iconSource: PlayerManager.volume > 0 ? "qrc:/assets/icons/volumeOn.png" : "qrc:/assets/icons/volumeOff.png"
                hint: PlayerManager.volume > 0 ? "Mute" : "Unmute"
                enabled: PlayerManager.ready
                opacity: PlayerManager.volume > 0 ? 1 : 0.5

                onClicked: {
                    if (PlayerManager.volume > 0) {
                        bar.volumeBeforeMute = PlayerManager.volume
                        PlayerManager.setVolume(0)
                    } else {
                        PlayerManager.setVolume(bar.volumeBeforeMute)
                    }
                }
            }

            LACSlider {
                id: volume

                Layout.fillWidth: true
                from: 0
                to: 100
                stepSize: 1
                enabled: PlayerManager.ready
                Accessible.name: "Volume"
                onMoved: PlayerManager.setVolume(value / 100)

                Binding {
                    target: volume
                    property: "value"
                    value: PlayerManager.volume * 100
                    when: !volume.pressed
                    restoreMode: Binding.RestoreNone
                }

                ToolTip.visible: hovered || pressed
                ToolTip.text: Math.round(value) + "%"
            }
        }
    }

    Dialog {
        id: lyricsDialog

        parent: Overlay.overlay
        width: Math.max(0, Math.min(560, parent ? parent.width - 32 : 560))
        height: Math.max(0, Math.min(600, parent ? parent.height - 32 : 600))
        x: parent ? (parent.width - width) / 2 : 0
        y: parent ? (parent.height - height) / 2 : 0

        modal: true
        focus: true

        title: "Lyrics: " + bar.trackTitle
        standardButtons: Dialog.Close
        closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutside

        background: Rectangle {
            color: "#1D202C"
            radius: 12
            border.color: "#353B4F"
        }

        header: Label {
            text: lyricsDialog.title
            padding: 18

            color: "#FFFFFF"
            font.family: "Arial"
            font.pixelSize: 18
            font.bold: true
            wrapMode: Text.WordWrap
        }

        contentItem: ScrollView {
            id: lyricsScroll

            clip: true
            contentWidth: availableWidth

            ScrollBar.horizontal.policy: ScrollBar.AlwaysOff

            TextArea {
                width: lyricsScroll.availableWidth
                text: bar.lyricsText
                textFormat: TextEdit.PlainText

                readOnly: true
                selectByMouse: true
                wrapMode: TextEdit.Wrap

                color: "#FFFFFF"
                font.family: "Arial"
                font.pixelSize: 16
                padding: 12

                background: Rectangle {
                    color: "transparent"
                }
            }
        }
        onClosed: lyricsButton.forceActiveFocus()
    }

    Connections {
        target: PlayerManager

        function onMediaChanged() {
            lyricsDialog.close()
        }
    }

    function formatTime(milliseconds)
    {
        const totalS = Math.max(0, Math.floor(milliseconds / 1000))
        const h = Math.floor(totalS / 3600)
        const m = Math.floor((totalS % 3600) / 60)
        const s = totalS % 60

        const sText = s < 10 ? "0" + s : String(s)

        if (h > 0) {
            const mText = m < 10 ? "0" + m : String(m)
            return h + ":" + mText + ":" + sText
        }

        return m + ":" + sText
    }
}
