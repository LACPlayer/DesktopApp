import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import LACPlayerModule

Page {
    id: homePage

    property color backgroundColor

    background: Rectangle {
        color: homePage.backgroundColor
    }

    RowLayout {
        anchors.fill: parent
        spacing: 0

        Rectangle {
            Layout.preferredWidth: 220
            Layout.fillHeight: true
            color: "#2b2d42"

            ColumnLayout {
                anchors.fill: parent
                anchors.margins: 12
                spacing: 8

                Repeater {
                    model: ["Home", "Movies", "Series", "Music", "Podcasts", "Extensions"]

                    delegate: Button {
                        id: navBtn
                        required property string modelData
                        required property int index

                        text: modelData
                        Layout.fillWidth: true
                        Layout.preferredHeight: 42
                        hoverEnabled: true

                        property bool isActive: contentStack.currentIndex === index

                        HoverHandler {
                            cursorShape: Qt.PointingHandCursor
                        }

                        background: Rectangle {
                            radius: 8
                            color: navBtn.isActive ? "#353B4F" : (navBtn.hovered ? "#272B3A" : "transparent")
                        }

                        contentItem: Text {
                            text: navBtn.text
                            color: navBtn.isActive ? "#FFFFFF" : "#C7C9D3"
                            font.pixelSize: 15
                            font.bold: navBtn.isActive
                            leftPadding: 12
                            verticalAlignment: Text.AlignVCenter
                        }

                        onClicked: StackController.goToPage(index)
                    }
                }

                Item {
                    Layout.fillHeight: true
                }

                Button {
                    id: settingsBtn
                    text: "Settings"
                    Layout.fillWidth: true
                    Layout.preferredHeight: 42
                    hoverEnabled: true

                    property bool isActive: contentStack.currentIndex === Globals.CategoryIndex.Settings

                    HoverHandler {
                        cursorShape: Qt.PointingHandCursor
                    }

                    background: Rectangle {
                        radius: 8
                        color: settingsBtn.isActive ? "#353B4F" : (settingsBtn.hovered ? "#272B3A" : "transparent")
                    }

                    contentItem: Text {
                        text: settingsBtn.text
                        color: settingsBtn.isActive ? "#FFFFFF" : "#C7C9D3"
                        font.pixelSize: 15
                        font.bold: settingsBtn.isActive
                        leftPadding: 12
                        verticalAlignment: Text.AlignVCenter
                    }

                    onClicked: StackController.goToPage(Globals.CategoryIndex.Settings)
                }

                Button {
                    id: profileBtn
                    text: "Profile"
                    Layout.fillWidth: true
                    Layout.preferredHeight: 42
                    hoverEnabled: true

                    property bool isActive: contentStack.currentIndex === Globals.CategoryIndex.Profile

                    HoverHandler {
                        cursorShape: Qt.PointingHandCursor
                    }

                    background: Rectangle {
                        radius: 8
                        color: profileBtn.isActive ? "#353B4F" : (profileBtn.hovered ? "#272B3A" : "transparent")
                    }

                    contentItem: Text {
                        text: profileBtn.text
                        color: profileBtn.isActive ? "#FFFFFF" : "#C7C9D3"
                        font.pixelSize: 15
                        font.bold: profileBtn.isActive
                        leftPadding: 12
                        verticalAlignment: Text.AlignVCenter
                    }

                    onClicked: StackController.goToPage(Globals.CategoryIndex.Profile)
                }
            }
        }

        StackLayout {
            id: contentStack
            
            Layout.fillWidth: true
            Layout.fillHeight: true
            currentIndex: StackController.currentPageIndex

            LACScrollView {
                id: homePageContentScrollView

                leftPadding: 36
                topPadding: 32
                rightPadding: 36
                bottomPadding: 36

                contentHeight: homePageContentColumn.implicitHeight

                HomeContent {
                    id: homePageContentColumn

                    width: homePageContentScrollView.availableWidth
                }
            }

            //MoviesContent {}
            LACScrollView {
                id: moviesPageScrollView

                contentHeight: moviesPageContentColumn.implicitHeight

                ColumnLayout {
                    id: moviesPageContentColumn

                    width: moviesPageScrollView.availableWidth
                    spacing: 16

                    Label {
                        text: "Movies Page"
                        color: "white"
                    }
                }
            }

            //SeriesContent {}
            LACScrollView {
                id: seriesPageScrollView

                contentHeight: seriesPageContentColumn.implicitHeight

                ColumnLayout {
                    id: seriesPageContentColumn

                    width: seriesPageScrollView.availableWidth
                    spacing: 16

                    Label {
                        text: "Series Page"
                        color: "white"
                    }
                }
            }

            //MusicContent {}
            // LACScrollView {
            //     id: musicPageScrollView

            //     contentHeight: musicPageContentColumn.implicitHeight

            //     ColumnLayout {
            //         id: musicPageContentColumn

            //         width: musicPageScrollView.availableWidth
            //         spacing: 16

            //         Label {
            //             text: "Music Page"
            //             color: "white"
            //         }
            //     }
            // }
            MusicPage {
                id: musicPageContent
            }

            //PodcastsContent {}
            LACScrollView {
                id: podcastsPageScrollView

                contentHeight: podcastsPageContentColumn.implicitHeight

                ColumnLayout {
                    id: podcastsPageContentColumn

                    width: podcastsPageScrollView.availableWidth
                    spacing: 16

                    Label {
                        text: "Podcasts Page"
                        color: "white"
                    }
                }
            }

            //ExtensionsContent {}
            LACScrollView {
                id: extensionsPageScrollView

                contentHeight: extensionsPageContentColumn.implicitHeight

                ColumnLayout {
                    id: extensionsPageContentColumn

                    width: extensionsPageScrollView.availableWidth
                    spacing: 16

                    Label {
                        text: "Extensions Page"
                        color: "white"
                    }
                }
            }

            //SettingsContent {}
            LACScrollView {
                id: settingsPageScrollView

                contentHeight: settingsPageContentColumn.implicitHeight

                ColumnLayout {
                    id: settingsPageContentColumn

                    width: settingsPageScrollView.availableWidth
                    spacing: 16

                    Label {
                        text: "Settings Page"
                        color: "white"
                    }
                }
            }

            //ProfileContent {}
            LACScrollView {
                id: profilePageScrollView

                leftPadding: 36
                topPadding: 32
                rightPadding: 36
                bottomPadding: 36

                contentHeight: profilePageContentColumn.implicitHeight

                ProfileContent {
                    id: profilePageContentColumn

                    width: profilePageScrollView.availableWidth
                }
            }
        }
    }
}
