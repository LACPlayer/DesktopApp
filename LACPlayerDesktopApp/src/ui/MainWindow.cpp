#include "../../../includes/ui/MainWindow.hpp"

#include "../../includes/core/AuthManager.hpp"
#include "../../includes/core/PairingManager.hpp"
#include "../../includes/core/ZeroConfManager.hpp"
#include "../../includes/ui/auth/LoginPage.hpp"
#include "../../includes/ui/auth/RegisterPage.hpp"
#include "../../includes/ui/home/HomePage.hpp"
#include "../../includes/ui/home/PairingPage.hpp"
#include "../../includes/ui/movies/MoviesPage.hpp"
#include "../../includes/ui/series/SeriesPage.hpp"
#include "../../includes/ui/music/MusicPage.hpp"
#include "../../includes/ui/podcasts/PodcastsPage.hpp"

#include <QStackedWidget>
#include <QSqlDatabase>
#include <QLabel>
#include <QVBoxLayout>
#include <QWidget>
#include <QMessageBox>

MainWindow::MainWindow(
    AuthManager& authManager,
    QSqlDatabase& database,
    QWidget *parent
)
    : QMainWindow(parent),
      authManager_(authManager),
      database_(database)
{
    setWindowTitle("LACPlayer");
    resize(1120, 720);
    setMinimumSize(900, 600);

    stackedWidget_ = new QStackedWidget(this);
    setCentralWidget(stackedWidget_);
    stackedWidget_->setStyleSheet("background-color: #1D202C;");

    zeroConfManager_ = new ZeroConfManager(this);
    pairingManager_ = new PairingManager();

    loginPage_ = new LoginPage(this);
    stackedWidget_->addWidget(loginPage_);

    registerPage_ = new RegisterPage(this);
    stackedWidget_->addWidget(registerPage_);

    homePage_ = new HomePage(this);
    stackedWidget_->addWidget(homePage_);

    moviesPage_ = new MoviesPage(database_, this);
    stackedWidget_->addWidget(moviesPage_);

    seriesPage_ = new SeriesPage(this);
    stackedWidget_->addWidget(seriesPage_);

    musicPage_ = new MusicPage(this);
    stackedWidget_->addWidget(musicPage_);

    podcastsPage_ = new PodcastsPage(database_, this);
    stackedWidget_->addWidget(podcastsPage_);

    connect(
        loginPage_,
        &LoginPage::loginRequested,
        this,
        &MainWindow::handleLogin
    );

    connect(
        loginPage_,
        &LoginPage::registerRequested,
        this,
        [this]() {
            registerPage_->clearError();
            stackedWidget_->setCurrentWidget(registerPage_);
        }
    );

    connect(
        registerPage_,
        &RegisterPage::registerRequested,
        this,
        &MainWindow::handleRegister
    );

    connect(
        registerPage_,
        &RegisterPage::loginRequested,
        this,
        [this]() {
            loginPage_->clearError();
            stackedWidget_->setCurrentWidget(loginPage_);
        }
    );

    connect(
        homePage_,
        &HomePage::logoutRequested,
        this,
        &MainWindow::handleLogout
    );
    
    connect(
        homePage_,
        &HomePage::joinRemoteRequested,
        this,
        [this]() {
            if (!zeroConfManager_->start(8090)) {
                QMessageBox::warning(
                    this,
                    "ZeroConf",
                    "Unable to publish the LACPlayer service.\n"
                    "Check that Avahi is installed and running."
                );
                return;
            }

            auto *pairingPage = new PairingPage(*pairingManager_, this);

            pairingPage->setAttribute(Qt::WA_DeleteOnClose);

            connect(
                pairingPage,
                &QDialog::finished,
                this,
                [this]() {
                    zeroConfManager_->stop();
                }
            );

            pairingPage->exec();
        }
    );

    connect(
        moviesPage_,
        &MoviesPage::logoutRequested,
        this,
        &MainWindow::handleLogout
    );

    connect(
        seriesPage_,
        &SeriesPage::logoutRequested,
        this,
        &MainWindow::handleLogout
    );

    connect(
        musicPage_,
        &MusicPage::logoutRequested,
        this,
        &MainWindow::handleLogout
    );

    connect(
        podcastsPage_,
        &PodcastsPage::logoutRequested,
        this,
        &MainWindow::handleLogout
    );

    auto navigateToSection = [this](const QString& section) {

        homePage_->setActiveSection(section);
        moviesPage_->setActiveSection(section);
        seriesPage_->setActiveSection(section);
        musicPage_->setActiveSection(section);
        podcastsPage_->setActiveSection(section);


        if (section == "Home") {
            stackedWidget_->setCurrentWidget(homePage_);
        }
        else if (section == "Movies") {
            moviesPage_->refreshMovies();
            stackedWidget_->setCurrentWidget(moviesPage_);
        }
        else if (section == "Series") {
            stackedWidget_->setCurrentWidget(seriesPage_);
        }
        else if (section == "Music") {
            stackedWidget_->setCurrentWidget(musicPage_);
        }
        else if (section == "Podcasts") {
            stackedWidget_->setCurrentWidget(podcastsPage_);
        }
    };

    connect(
        homePage_,
        &HomePage::navigationRequested,
        this,
        navigateToSection
    );

    connect(
        moviesPage_,
        &MoviesPage::navigationRequested,
        this,
        navigateToSection
    );

    connect(
        seriesPage_,
        &SeriesPage::navigationRequested,
        this,
        navigateToSection
    );

    connect(
        musicPage_,
        &MusicPage::navigationRequested,
        this,
        navigateToSection
    );

    connect(
        podcastsPage_,
        &PodcastsPage::navigationRequested,
        this,
        navigateToSection
    );


    stackedWidget_->setCurrentWidget(loginPage_);
}

void MainWindow::handleLogin(
    const QString& username,
    const QString& password
)
{
    loginPage_->clearError();

    QString errorMessage;

    if (!authManager_.loginUser(
            username,
            password,
            &errorMessage
        )) {
        loginPage_->showError(errorMessage);
        return;
    }

    homePage_->setUsername(username);

    homePage_->setActiveSection("Home");
    moviesPage_->setActiveSection("Home");
    seriesPage_->setActiveSection("Home");
    musicPage_->setActiveSection("Home");
    podcastsPage_->setActiveSection("Home");

    stackedWidget_->setCurrentWidget(homePage_);
}

void MainWindow::handleRegister(
    const QString& firstName,
    const QString& lastName,
    const QString& email,
    const QString& username,
    const QString& password,
    const QString& confirmPassword
)
{
    registerPage_->clearError();

    if (password != confirmPassword) {
        registerPage_->showError(
            "Passwords do not match."
        );
        return;
    }

    QString errorMessage;

    bool success = authManager_.registerUser(
        firstName,
        lastName,
        email,
        username,
        password,
        &errorMessage
    );

    if (!success) {
        registerPage_->showError(errorMessage);
        return;
    }

    stackedWidget_->setCurrentWidget(loginPage_);

    loginPage_->showError(
        "Account created successfully! You can now sign in."
    );
}

void MainWindow::handleLogout()
{
    loginPage_->clearError();

    homePage_->setUsername("User");

    homePage_->setActiveSection("Home");
    moviesPage_->setActiveSection("Home");
    seriesPage_->setActiveSection("Home");
    musicPage_->setActiveSection("Home");
    podcastsPage_->setActiveSection("Home");

    stackedWidget_->setCurrentWidget(loginPage_);
}
