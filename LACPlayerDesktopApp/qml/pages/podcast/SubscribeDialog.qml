import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import LACPlayerModule
import "../../components"

Dialog {
    id: dialog

    modal: true
    padding: 20
    title: "Subscribe to Podcast"

    onOpened: feedUrl.forceActiveFocus()

    background: Rectangle {
        color: "#1D202C"
        radius: 12
        border.width: 1
        border.color: "#353B4F"
    }

    header: Label {
        text: dialog.title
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

            Layout.fillWidth: true
            Layout.fillHeight: true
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
                onClicked: dialog.close()
            }

            LACActionButton {
                text: "Subscribe"
                enabled: PodcastManager.canSubscribe && !PodcastManager.busy

                onClicked: PodcastManager.subscribePreview()
            }
        }
    }
    function resetInput()
    {
        feedUrl.clear()
        PodcastManager.resetPreview()
    }
}