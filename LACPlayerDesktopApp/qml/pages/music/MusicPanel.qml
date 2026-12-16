import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import LACPlayerModule
import "../../components"

LACPanel {
    id: panel

    property var playlists: []
    property int likedSongCount: 0

    signal createPlaylistRequested()

    title: "Playlists"
    actionVisible: true
    actionText: "+"
    actionHint: "Create New playlist"
    onActionRequested: panel.createPlaylistRequested()

    ColumnLayout {
        anchors.fill: parent
        spacing: 16

        Rectangle {
            Layout.fillWidth: true
            Layout.rightMargin: 10
            Layout.preferredHeight: 66

            radius: 8
            color: "#353B4F"

            RowLayout {
                anchors.fill: parent
                anchors.margins: 10
                spacing: 10

                Label {
                    Layout.preferredWidth: 34

                    text: "♥"
                    color: "#C2CEFF"
                    font.pixelSize: 26
                    horizontalAlignment: Text.AlignHCenter
                }

                ColumnLayout {
                    Layout.fillWidth: true
                    Layout.minimumWidth: 0
                    spacing: 4

                    Label {
                        Layout.fillWidth: true

                        text: "Liked songs"
                        color: "#FFFFFF"
                        font.family: "Arial"
                        font.pixelSize: 13
                        font.bold: true
                        elide: Text.ElideRight
                    }

                    Label {
                        text: panel.likedSongCount
                              + (panel.likedSongCount === 1
                                 ? " track" : " tracks")

                        color: "#9FA8BD"
                        font.family: "Arial"
                        font.pixelSize: 11
                    }
                }
            }
        }

        Item {
            Layout.fillWidth: true
            Layout.fillHeight: true

            LACScrollView {
                id: playlistScroll

                anchors.fill: parent
                padding: 0
                rightPadding: 10

                background: Rectangle {
                    color: "transparent"
                }

                ScrollBar.vertical.background: Rectangle {
                    color: "transparent"
                }

                ListView {
                    id: list

                    clip: true
                    spacing: 8
                    boundsBehavior: Flickable.StopAtBounds
                    model: panel.playlists

                    delegate: Rectangle {
                        id: row

                        required property var modelData

                        width: list.width
                        height: 66
                        radius: 8
                        color: "#2B2D42"

                        RowLayout {
                            anchors.fill: parent
                            anchors.margins: 10
                            spacing: 10

                            Rectangle {
                                Layout.preferredWidth: 42
                                Layout.preferredHeight: 42

                                color: "#353B4F"
                                radius: 6
                                clip: true

                                Image {
                                    id: cover

                                    anchors.fill: parent
                                    source: row.modelData.coverImageUrl || ""

                                    sourceSize.width: 84
                                    sourceSize.height: 84

                                    fillMode: Image.PreserveAspectCrop
                                    asynchronous: true
                                    visible: status === Image.Ready
                                }

                                Label {
                                    anchors.centerIn: parent

                                    text: "♫"
                                    color: "#C7C9D3"
                                    font.pixelSize: 23
                                    visible: cover.status !== Image.Ready
                                }
                            }

                            ColumnLayout {
                                Layout.fillWidth: true
                                Layout.minimumWidth: 0
                                spacing: 5

                                Label {
                                    Layout.fillWidth: true

                                    text: row.modelData.name || "Untitled playlist"
                                    color: "#FFFFFF"
                                    font.family: "Arial"
                                    font.pixelSize: 13
                                    font.bold: true
                                    elide: Text.ElideRight
                                }

                                Label {
                                    Layout.fillWidth: true

                                    readonly property int trackCount:
                                        row.modelData.trackCount || 0

                                    text: trackCount
                                          + (trackCount === 1
                                             ? " track" : " tracks")

                                    color: "#9FA8BD"
                                    font.family: "Arial"
                                    font.pixelSize: 11
                                    elide: Text.ElideRight
                                }
                            }
                        }
                    }
                }
            }

            Label {
                anchors.centerIn: parent
                width: Math.max(0, playlistScroll.availableWidth - 16)

                visible: list.count === 0
                text: "No playlists yet.\nUse + to create one."

                color: "#9FA8BD"
                font.family: "Arial"
                font.pixelSize: 12
                horizontalAlignment: Text.AlignHCenter
                wrapMode: Text.WordWrap
            }
        }
    }
}