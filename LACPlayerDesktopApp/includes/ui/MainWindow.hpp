#ifndef MAINWINDOW_HPP
#define MAINWINDOW_HPP

/*
#include <QMainWindow>
#include <QSqlDatabase>

class AuthManager;
class LoginPage;
class RegisterPage;
class QStackedWidget;
class HomePage;
class MoviesPage;
class PairingManager;
class ZeroConfManager;
class SeriesPage;
class MusicPage;
class PodcastsPage;
class SettingsPage;

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(
        AuthManager& authManager,
        QSqlDatabase& database,
        QWidget *parent = nullptr
        );

private:
    void handleLogin(
        const QString& username,
        const QString& password
        );

    void handleRegister(
        const QString& firstName,
        const QString& lastName,
        const QString& email,
        const QString& username,
        const QString& password,
        const QString& confirmPassword
        );

    void handleLogout();

    AuthManager& authManager_;
    QSqlDatabase database_;
    QStackedWidget *stackedWidget_;
    LoginPage *loginPage_;
    RegisterPage *registerPage_;
    HomePage *homePage_;
    MoviesPage *moviesPage_;
    PairingManager *pairingManager_ = nullptr;
    ZeroConfManager *zeroConfManager_ = nullptr;
    SeriesPage *seriesPage_;
    MusicPage *musicPage_;
    PodcastsPage *podcastsPage_;
    SettingsPage *settingsPage_;
};
*/

#endif
