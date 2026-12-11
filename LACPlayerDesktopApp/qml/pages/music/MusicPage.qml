import QtQuick
import QtQuick.Controls

Item {
    id: root
    property var tracks: musicTracks

    Rectangle {
        anchors.fill: parent
        color: "#1D202C"
    }

    ScrollView {
        id: scrollView

        anchors.fill: parent
        clip: true

        Column {
            width: scrollView.availableWidth
            spacing: 24
            topPadding: 32
            bottomPadding: 36
            leftPadding: 36
            rightPadding: 36

            Row {
                width: parent.width
                spacing: 12

                Text {
                    text: "Music"
                    color: "#FFFFFF"
                    font.pixelSize: 28
                    font.bold: true
                    anchors.verticalCenter: parent.verticalCenter
                }

                Item {
                    width: parent.width - 280
                    height: 1
                }

                Button {
                    text: "Scan Music"
                    width: 130
                    height: 38

                    onClicked: {
                        musicPageBridge.scanMusic()
                    }

                    background: Rectangle {
                        color: parent.down ? "#626B80" : "#757E93"
                        radius: 10
                    }

                    contentItem: Text {
                        text: parent.text
                        color: "#FFFFFF"
                        font.pixelSize: 12
                        font.bold: true
                        horizontalAlignment: Text.AlignHCenter
                        verticalAlignment: Text.AlignVCenter
                    }
                }
            }

            Text {
                text: "Your Library"
                color: "#FFFFFF"
                font.pixelSize: 18
                font.bold: true
            }

            Text {
                text: root.tracks.length + " tracks"
                color: "#757E93"
                font.pixelSize: 12
            }

            Grid {
                width: parent.width
                columns: Math.max(1, Math.floor((width + 18) / 208))
                spacing: 18

                Repeater {
                    model: root.tracks

                    delegate: Rectangle {
                        width: 150
                        height: 195
                        radius: 10
                        color: "#2b2d42"
                        border.color: "#353B4F"
                        border.width: 1

                        Column {
                            anchors.fill: parent
                            anchors.margins: 12
                            spacing: 8

                            Item {
                                width: parent.width
                                height: 125

                                Image {
                                    id: coverImage
                                    anchors.fill: parent
                                    source: modelData.coverImageUrl || ""
                                    fillMode: Image.PreserveAspectCrop
                                    asynchronous: true
                                    visible: status === Image.Ready
                                }

                                Text {
                                    anchors.centerIn: parent
                                    text: "♫"
                                    color: "#FFFFFF"
                                    font.pixelSize: 42
                                    visible: !coverImage.visible
                                }
                            }

                            Text {
                                width: parent.width
                                text: modelData.title
                                color: "#FFFFFF"
                                font.pixelSize: 13
                                font.bold: true
                                horizontalAlignment: Text.AlignHCenter
                                wrapMode: Text.WordWrap
                            }

                            Text {
                                width: parent.width
                                text: modelData.artist + " • " + modelData.duration
                                color: "#757E93"
                                font.pixelSize: 11
                                horizontalAlignment: Text.AlignHCenter
                                elide: Text.ElideRight
                            }
                        }
                    }
                }
            }
        }
    }
}
