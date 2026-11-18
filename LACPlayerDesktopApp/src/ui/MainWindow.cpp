#include "MainWindow.hpp"

#include "auth/LoginPage.hpp"
#include "auth/RegisterPage.hpp"
#include "../core/AuthManager.hpp"

#include <QStackedWidget>
#include <QLabel>
#include <QVBoxLayout>
#include <QWidget>

MainWindow::MainWindow(
    AuthManager& authManager,
    QWidget *parent
    )
    : QMainWindow(parent),
    authManager_(authManager)
{
    setWindowTitle("LACPlayer");
    resize(1000, 650);

    stackedWidget_ = new QStackedWidget(this);
    setCentralWidget(stackedWidget_);
    stackedWidget_->setStyleSheet("background-color: #FFFFFF;");

    loginPage_ = new LoginPage(this);
    stackedWidget_->addWidget(loginPage_);

    registerPage_ = new RegisterPage(this);
    stackedWidget_->addWidget(registerPage_);

    auto *homePage = new QWidget(this);
    auto *homeLayout = new QVBoxLayout(homePage);

    auto *welcomeLabel = new QLabel(
        "Welcome to LACPlayer!",
        homePage
        );

    welcomeLabel->setAlignment(Qt::AlignCenter);
    welcomeLabel->setStyleSheet(
        "font-size: 28px;"
        "font-weight: bold;"
        );

    homeLayout->addWidget(welcomeLabel);

    stackedWidget_->addWidget(homePage);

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

    stackedWidget_->setCurrentIndex(2);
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
