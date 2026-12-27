// // #include "ui/MainWindow.hpp"

// // #include "../../includes/core/AuthManager.hpp"
// // #include "../../includes/core/PairingManager.hpp"
// // #include "../../includes/core/ZeroConfManager.hpp"
// // #include "../../includes/ui/auth/LoginPage.hpp"
// // #include "../../includes/ui/auth/RegisterPage.hpp"
// // #include "../../includes/ui/home/HomePage.hpp"
// // #include "../../includes/ui/home/PairingPage.hpp"
// // #include "../../includes/ui/movies/MoviesPage.hpp"
// // #include "../../includes/ui/series/SeriesPage.hpp"
// // #include "../../includes/ui/music/MusicPage.hpp"
// // #include "../../includes/ui/podcasts/PodcastsPage.hpp"
// // #include "../../includes/ui/settings/SettingsPage.hpp"

// // #include <QStackedWidget>
// #include <QSqlDatabase>
// // #include <QMessageBox>

// MainWindow::MainWindow(
//     AuthManager& authManager, QSqlDatabase& database, QWidget* parent
// )
//     : QMainWindow(parent)
//     , authManager_(authManager)
//     , database_(database)
// {
//     // setWindowTitle("LACPlayer");
//     // resize(1120, 720);
//     // setMinimumSize(900, 600);

//     // stackedWidget_ = new QStackedWidget(this);
//     // setCentralWidget(stackedWidget_);
//     // stackedWidget_->setStyleSheet("background-color: #1D202C;");

//     zeroConfManager_ = new ZeroConfManager(this);
//     pairingManager_ = new PairingManager();

//     // loginPage_ = new LoginPage(this);
//     // registerPage_ = new RegisterPage(this);
//     // homePage_ = new HomePage(this);
//     // moviesPage_ = new MoviesPage(database_, this);
//     // seriesPage_ = new SeriesPage(database_, this);
//     // musicPage_ = new MusicPage(this);
//     // podcastsPage_ = new PodcastsPage(database_, this);
//     // settingsPage_ = new SettingsPage(database_, this);

//     // stackedWidget_->addWidget(loginPage_);
//     // stackedWidget_->addWidget(registerPage_);
//     // stackedWidget_->addWidget(homePage_);
//     // stackedWidget_->addWidget(moviesPage_);
//     // stackedWidget_->addWidget(seriesPage_);
//     // stackedWidget_->addWidget(musicPage_);
//     // stackedWidget_->addWidget(podcastsPage_);
//     // stackedWidget_->addWidget(settingsPage_);

//     // connect(loginPage_, &LoginPage::loginRequested, this, &MainWindow::handleLogin);
//     // connect(loginPage_, &LoginPage::registerRequested, this, [this]() {
//     //     registerPage_->clearError();
//     //     stackedWidget_->setCurrentWidget(registerPage_);
//     // });

//     // connect(registerPage_, &RegisterPage::registerRequested, this, &MainWindow::handleRegister);
//     // connect(registerPage_, &RegisterPage::loginRequested, this, [this]() {
//     //     loginPage_->clearError();
//     //     stackedWidget_->setCurrentWidget(loginPage_);
//     // });

//     connect(homePage_, &HomePage::joinRemoteRequested, this, [this]() {
//         if (!zeroConfManager_->start(8090))
//         {
//             QMessageBox::warning(
//                 this,
//                 "ZeroConf",
//                 "Unable to publish the LACPlayer service.\n"
//                 "Check that Avahi is installed and running."
//             );
//             return;
//         }

//         auto* pairingPage = new PairingPage(*pairingManager_, this);
//         pairingPage->setAttribute(Qt::WA_DeleteOnClose);

//         connect(pairingPage, &QDialog::finished, this, [this]() { zeroConfManager_->stop(); });

//         pairingPage->exec();
//     });

//     connect(homePage_, &HomePage::logoutRequested, this, &MainWindow::handleLogout);
//     connect(moviesPage_, &MoviesPage::logoutRequested, this, &MainWindow::handleLogout);
//     connect(seriesPage_, &SeriesPage::logoutRequested, this, &MainWindow::handleLogout);
//     connect(musicPage_, &MusicPage::logoutRequested, this, &MainWindow::handleLogout);
//     connect(podcastsPage_, &PodcastsPage::logoutRequested, this, &MainWindow::handleLogout);
//     connect(settingsPage_, &SettingsPage::logoutRequested, this, &MainWindow::handleLogout);

//     auto navigateToSection = [this](const QString& section) {
//         homePage_->setActiveSection(section);
//         moviesPage_->setActiveSection(section);
//         seriesPage_->setActiveSection(section);
//         musicPage_->setActiveSection(section);
//         podcastsPage_->setActiveSection(section);
//         settingsPage_->setActiveSection(section);

//         if (section == "Home")
//         { // TODO: change string to enum and if section to switch case
//             stackedWidget_->setCurrentWidget(homePage_);
//         }
//         else if (section == "Movies")
//         {
//             moviesPage_->refreshMovies();
//             stackedWidget_->setCurrentWidget(moviesPage_);
//         }
//         else if (section == "Series")
//         {
//             stackedWidget_->setCurrentWidget(seriesPage_);
//         }
//         else if (section == "Music")
//         {
//             stackedWidget_->setCurrentWidget(musicPage_);
//         }
//         else if (section == "Podcasts")
//         {
//             stackedWidget_->setCurrentWidget(podcastsPage_);
//         }
//         else if (section == "Settings")
//         {
//             stackedWidget_->setCurrentWidget(settingsPage_);
//         }
//     };

//     connect(homePage_, &HomePage::navigationRequested, this, navigateToSection);
//     connect(moviesPage_, &MoviesPage::navigationRequested, this, navigateToSection);
//     connect(seriesPage_, &SeriesPage::navigationRequested, this, navigateToSection);
//     connect(musicPage_, &MusicPage::navigationRequested, this, navigateToSection);
//     connect(podcastsPage_, &PodcastsPage::navigationRequested, this, navigateToSection);
//     connect(settingsPage_, &SettingsPage::navigationRequested, this, navigateToSection);

//     // stackedWidget_->setCurrentWidget(loginPage_);
// }

// /*
// void MainWindow::handleLogin(const QString &username, const QString &password)
// {
//     //loginPage_->clearError();

//     //QString errorMessage;

//     //if (!authManager_.loginUser(username, password, &errorMessage)) {
//     //    loginPage_->showError(errorMessage);
//     //    return;
//     //}

//     homePage_->setUsername(username);

//     homePage_->setActiveSection("Home");
//     moviesPage_->setActiveSection("Home");
//     seriesPage_->setActiveSection("Home");
//     musicPage_->setActiveSection("Home");
//     podcastsPage_->setActiveSection("Home");
//     settingsPage_->setActiveSection("Home");

//     stackedWidget_->setCurrentWidget(homePage_);
// }
// */

// /*
// void MainWindow::handleRegister(
//     const QString &firstName,
//     const QString &lastName,
//     const QString &email,
//     const QString &username,
//     const QString &password,
//     const QString &confirmPassword
// )
// {
//     //registerPage_->clearError();

//     //if (password != confirmPassword) {
//     //    registerPage_->showError("Passwords do not match.");
//     //    return;
//     //}

//     //QString errorMessage;

//     //if (!authManager_.registerUser(
//     //        firstName, lastName, email, username, password, &errorMessage)) {
//     //    registerPage_->showError(errorMessage);
//     //    return;
//     //}

//     //stackedWidget_->setCurrentWidget(loginPage_);
//     //loginPage_->showError("Account created successfully! You can now sign in.");
// }
// */

// void MainWindow::handleLogout()
// {
//     loginPage_->clearError();
//     homePage_->setUsername("User");

//     homePage_->setActiveSection("Home");
//     moviesPage_->setActiveSection("Home");
//     seriesPage_->setActiveSection("Home");
//     musicPage_->setActiveSection("Home");
//     podcastsPage_->setActiveSection("Home");
//     settingsPage_->setActiveSection("Home");

//     stackedWidget_->setCurrentWidget(loginPage_);
// }
