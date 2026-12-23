import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import LACPlayerModule

LACPanel {
    id: queuePanel

    readonly property var queueList: QueueManager.queueList
    readonly property var nextUpList: QueueManager.nextUpList.slice(queuePanel.nextUpStart)
    readonly property int nextUpStart: Math.max(0, QueueManager.currentIndex + 1)

    implicitWidth: 360

    title: "Queue"
    actionVisible: false

    Flickable {
        id: panelScroll

        anchors.fill: parent
        clip: true

        contentWidth: width
        contentHeight: panelContent.implicitHeight
        flickableDirection: Flickable.VerticalFlick
        boundsBehavior: Flickable.StopAtBounds

        ScrollBar.vertical: ScrollBar {
            id: panelScrollBar

            width: 8
            policy: ScrollBar.AsNeeded
        }

        ColumnLayout {
            id: panelContent

            width: Math.max(0, panelScroll.width - 14)
            spacing: 20

            ColumnLayout {
                Layout.fillWidth: true
                spacing: 10
                visible: PlayerManager.hasMedia

                Label {
                    text: "Now Playing"
                    color: "#FFFFFF"
                    font.family: "Arial"
                    font.pixelSize: 14
                    font.bold: true
                }

                RowLayout {
                    Layout.fillWidth: true
                    spacing: 12

                    Rectangle {
                        Layout.preferredWidth: 48
                        Layout.preferredHeight: 48

                        radius: 6
                        color: "#2B3042"
                        clip: true

                        Image {
                            id: nowPlayingCover

                            anchors.fill: parent
                            source: PlayerManager.cover
                            sourceSize.width: 96
                            sourceSize.height: 96
                            asynchronous: true
                            fillMode: Image.PreserveAspectCrop
                            visible: status === Image.Ready
                        }

                        Label {
                            anchors.centerIn: parent
                            visible: nowPlayingCover.status !== Image.Ready
                            text: "♪"
                            color: "#9FA8BD"
                            font.pixelSize: 24
                        }
                    }

                    ColumnLayout {
                        Layout.fillWidth: true
                        Layout.minimumWidth: 0
                        spacing: 4

                        Label {
                            Layout.fillWidth: true

                            text: PlayerManager.title || "Unknown track"
                            color: "#FFFFFF"
                            font.family: "Arial"
                            font.pixelSize: 13
                            font.bold: true
                            elide: Text.ElideRight
                        }

                        Label {
                            Layout.fillWidth: true

                            text: PlayerManager.artist || "Unknown artist"
                            color: "#9FA8BD"
                            font.family: "Arial"
                            font.pixelSize: 12
                            elide: Text.ElideRight
                        }
                    }
                }
            }

            ColumnLayout {
                Layout.fillWidth: true
                visible: queuePanel.queueList.length > 0
                spacing: 12

                Label {
                    Layout.fillWidth: true

                    text: "Added to queue"
                    color: "#FFFFFF"
                    font.family: "Arial"
                    font.pixelSize: 14
                    font.bold: true
                }

                LACTrackList {
                    id: queuedTracks

                    Layout.fillWidth: true
                    Layout.preferredHeight:
                        count > 0 ? count * 72 + (count - 1) * spacing : 0
                    Layout.minimumHeight: Layout.preferredHeight
                    Layout.maximumHeight: Layout.preferredHeight

                    model: queuePanel.queueList
                    interactive: false
                    keyNavigationEnabled: true

                    ScrollBar.vertical: null

                    actionsVisible: false
                    playbackEnabled: true

                    onCurrentIndexChanged: Qt.callLater(queuePanel.revealCurrent, queuedTracks)

                    onTrackRequested: trackId => {
                        const row = queuedTracks.currentIndex

                        if (QueueManager.playQueueAt(row))
                            queuePanel.focusList()
                    }
                    onBackRequested: queuePanel.closeRequested()
                    onTopRequested: queuePanel.forceActiveFocus()

                    Keys.onDownPressed: event => {
                        if (currentIndex === count - 1 && nextTracks.count > 0) {
                            nextTracks.currentIndex = 0
                            nextTracks.forceActiveFocus()
                            queuePanel.revealCurrent(nextTracks)
                        } else {
                            event.accepted = false
                        }
                    }
                }
            }

            ColumnLayout {
                Layout.fillWidth: true
                visible: queuePanel.nextUpList.length > 0
                spacing: 12

                Label {
                    Layout.fillWidth: true

                    text: "Next Up"
                    color: "#FFFFFF"
                    font.family: "Arial"
                    font.pixelSize: 14
                    font.bold: true
                }

                LACTrackList {
                    id: nextTracks

                    Layout.fillWidth: true
                    Layout.preferredHeight: count > 0 ? count * 72 + (count - 1) * spacing : 0
                    Layout.minimumHeight: Layout.preferredHeight
                    Layout.maximumHeight: Layout.preferredHeight

                    model: queuePanel.nextUpList
                    interactive: false
                    keyNavigationEnabled: true

                    ScrollBar.vertical: null

                    actionsVisible: false
                    playbackEnabled: true

                    onCurrentIndexChanged: Qt.callLater(queuePanel.revealCurrent, nextTracks)

                    onTrackRequested: trackId => {
                        const row = nextTracks.currentIndex

                        if (row < 0)
                            return

                        const collectionIndex = queuePanel.nextUpStart + row

                        if (QueueManager.playNextUpAt(collectionIndex)) {
                            if (nextTracks.count > 0) {
                                nextTracks.currentIndex = 0
                                nextTracks.forceActiveFocus()
                                Qt.callLater(queuePanel.revealCurrent, nextTracks)
                            } else {
                                queuePanel.focusList()
                            }
                        }
                    }

                    onBackRequested: queuePanel.closeRequested()

                    onTopRequested: {
                        if (queuedTracks.count > 0) {
                            queuedTracks.currentIndex = queuedTracks.count - 1
                            queuedTracks.forceActiveFocus()
                            queuePanel.revealCurrent(queuedTracks)
                        } else {
                            queuePanel.forceActiveFocus()
                            panelScroll.contentY = 0
                        }
                    }
                }
            }
        }

        onContentHeightChanged: {
            const maxY = Math.max(0, contentHeight - height)

            if (contentY > maxY)
                contentY = maxY
        }
    }

    function revealCurrent(trackList)
    {
        if (!trackList.activeFocus || trackList.currentIndex < 0)
            return

        const rowY = trackList.currentIndex * (72 + trackList.spacing)
        const top = trackList.mapToItem(panelContent, 0, rowY).y
        const bottom = top + 72

        let targetY = panelScroll.contentY

        if (top < targetY)
            targetY = top
        else if (bottom > targetY + panelScroll.height)
            targetY = bottom - panelScroll.height

        const maxY = Math.max(0, panelScroll.contentHeight - panelScroll.height)
        panelScroll.contentY = Math.max(0, Math.min(targetY, maxY))
    }

    function focusList()
    {
        if (queuedTracks.count > 0) {
            queuedTracks.currentIndex = 0
            queuedTracks.forceActiveFocus()
            Qt.callLater(queuePanel.revealCurrent, queuedTracks)
        } else if (nextTracks.count > 0) {
            nextTracks.currentIndex = 0
            nextTracks.forceActiveFocus()
            Qt.callLater(queuePanel.revealCurrent, nextTracks)
        } else {
            queuePanel.forceActiveFocus()
            panelScroll.contentY = 0
        }
    }
}