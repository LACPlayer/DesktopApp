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

    ColumnLayout {
        anchors.fill: parent
        spacing: 12

        ColumnLayout {
            Layout.fillWidth: true
            spacing: 10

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
                visible: PlayerManager.hasMedia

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

            Label {
                Layout.fillWidth: true
                visible: !PlayerManager.hasMedia

                text: "No track selected."
                color: "#9FA8BD"
                font.family: "Arial"
                font.pixelSize: 12
            }
        }

        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: 1

            visible: queuePanel.queueList.length > 0
                     || queuePanel.nextUpList.length > 0
            color: "#353B4F"
        }

        ColumnLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.minimumHeight: 0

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
                Layout.fillHeight: true
                Layout.minimumHeight: 0

                model: queuePanel.queueList

                actionsVisible: false
                playbackEnabled: true

                onTrackRequested: trackId => {
                    const row = queuedTracks.currentIndex

                    if (QueueManager.playQueueAt(row))
                        queuePanel.focusList()
                }
                onBackRequested: queuePanel.closeRequested()
                onTopRequested: queuePanel.forceActiveFocus()
            }
        }

        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: 1

            visible: queuePanel.queueList.length > 0
                     && queuePanel.nextUpList.length > 0
            color: "#353B4F"
        }

        ColumnLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.minimumHeight: 0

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
                Layout.fillHeight: true
                Layout.minimumHeight: 0

                model: queuePanel.nextUpList

                actionsVisible: false
                playbackEnabled: true

                onTrackRequested: trackId => {
                    const row = nextTracks.currentIndex

                    if (row < 0)
                        return

                    const collectionIndex = queuePanel.nextUpStart + row

                    if (QueueManager.playNextUpAt(collectionIndex)) {
                        if (nextTracks.count > 0) {
                            nextTracks.currentIndex = 0
                            nextTracks.forceActiveFocus()
                        } else {
                            queuePanel.focusList()
                        }
                    }
                }

                onBackRequested: queuePanel.closeRequested()

                onTopRequested: {
                    if (queuedTracks.count > 0)
                        queuedTracks.forceActiveFocus()
                    else
                        queuePanel.forceActiveFocus()
                }
            }
        }
        Item {
            Layout.fillWidth: true
            Layout.fillHeight: true

            visible: queuePanel.queueList.length === 0
                     && queuePanel.nextUpList.length === 0
        }
    }

    function focusList() {
        if (queuedTracks.count > 0) {
            queuedTracks.currentIndex = 0
            queuedTracks.forceActiveFocus()
        } else if (nextTracks.count > 0) {
            nextTracks.currentIndex = 0
            nextTracks.forceActiveFocus()
        } else {
            queuePanel.forceActiveFocus()
        }
    }
}