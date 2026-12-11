import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import LACPlayerModule

ApplicationWindow {
    id: mainWindow

    title: "LACPlayer"
    visible: true
    width: 1120
    height: 720
    minimumWidth: 900
    minimumHeight: 600
    color: "#1D202C"
    background: Rectangle {
        color: color
    }

    function goToPage(index)
    {
        mainStack.currentIndex = index
    }

    StackLayout {
        id: mainStack
        anchors.fill: parent
        currentIndex: 1

        RegisterPage {
            backgroundColor: mainWindow.color
        }

        LoginPage {
            backgroundColor: mainWindow.color
        }

        HomePage {
            backgroundColor: mainWindow.color
        }
        
        //MoviesPage {}
        //SeriesPage {}
        //MusicPage {}
        //PodcastsPage {}
        //SettingsPage {}
    }
}
