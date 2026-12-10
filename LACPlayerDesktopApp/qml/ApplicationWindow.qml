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

    function loginSucceeded(username)
    {
        console.log("LOGGING IN... SUCCESSFULLY!!!");

        /*homePage_->setUsername(username);

        homePage_->setActiveSection("Home");
        moviesPage_->setActiveSection("Home");
        seriesPage_->setActiveSection("Home");
        musicPage_->setActiveSection("Home");
        podcastsPage_->setActiveSection("Home");
        settingsPage_->setActiveSection("Home");

        stackedWidget_->setCurrentWidget(homePage_);*/
    }

    StackLayout {
        anchors.fill: parent
        currentIndex: 1

        RegisterPage {
            backgroundColor: mainWindow.color
        }
        LoginPage {
            backgroundColor: mainWindow.color

            onLoginSucceeded: (username) => {
                mainWindow.loginSucceeded(username)
            }
        }
        //HomePage {}
        //MoviesPage {}
        //SeriesPage {}
        //MusicPage {}
        //PodcastsPage {}
        //SettingsPage {}
    }
}
