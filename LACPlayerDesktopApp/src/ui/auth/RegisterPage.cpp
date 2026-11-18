#include "RegisterPage.hpp"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLineEdit>
#include <QPushButton>
#include <QLabel>
#include <QFrame>

RegisterPage::RegisterPage(QWidget *parent)
    : QWidget(parent)
{
    setWindowTitle("LACPlayer - Register");

    auto *outerLayout = new QVBoxLayout(this);
    outerLayout->setAlignment(Qt::AlignCenter);

    auto *cardFrame = new QFrame(this);
    cardFrame->setObjectName("registerCard");
    cardFrame->setFixedWidth(480);
    cardFrame->setStyleSheet(
        "#registerCard {"
        "   background-color: #C7C9D3;"
        "   border-radius: 12px;"
        "}"
        "QLineEdit {"
        "   background-color: #FFFFFF;"
        "   color: #1D202C;"
        "   border: 1px solid #000000;"
        "   border-radius: 12px;"
        "   padding: 13px 18px;"
        "   font-size: 15px;"
        "}"
        "QLineEdit::placeholder {"
        "   color: #757E93;"
        "}"
        "QLineEdit:focus {"
        "   border: 1.5px solid #2b2d42;"
        "}"
        );

    auto *cardLayout = new QVBoxLayout(cardFrame);
    cardLayout->setContentsMargins(42, 42, 42, 28);
    cardLayout->setSpacing(18);

    auto *nameRowLayout = new QHBoxLayout();
    nameRowLayout->setSpacing(36);

    lastName_ = new QLineEdit(cardFrame);
    lastName_->setPlaceholderText("Last name");

    firstName_ = new QLineEdit(cardFrame);
    firstName_->setPlaceholderText("First name");

    nameRowLayout->addWidget(lastName_, 1);
    nameRowLayout->addWidget(firstName_, 1);

    email_ = new QLineEdit(cardFrame);
    email_->setPlaceholderText("Email address");

    username_ = new QLineEdit(cardFrame);
    username_->setPlaceholderText("Username");

    password_ = new QLineEdit(cardFrame);
    password_->setPlaceholderText("Password");
    password_->setEchoMode(QLineEdit::Password);

    confirmPassword_ = new QLineEdit(cardFrame);
    confirmPassword_->setPlaceholderText("Confirm password");
    confirmPassword_->setEchoMode(QLineEdit::Password);

    errorLabel_ = new QLabel(cardFrame);
    errorLabel_->setAlignment(Qt::AlignCenter);
    errorLabel_->setWordWrap(true);
    errorLabel_->setStyleSheet("color: #B00020; background: transparent; font-size: 13px;");
    errorLabel_->hide();

    registerButton_ = new QPushButton("Submit", cardFrame);
    registerButton_->setCursor(Qt::PointingHandCursor);
    registerButton_->setFixedWidth(145);
    registerButton_->setStyleSheet(
        "QPushButton {"
        "   background-color: #2b2d42;"
        "   color: #FFFFFF;"
        "   border: none;"
        "   border-radius: 10px;"
        "   padding: 11px 24px;"
        "   font-size: 16px;"
        "}"
        "QPushButton:hover {"
        "   background-color: #353B4F;"
        "}"
        "QPushButton:pressed {"
        "   background-color: #1D202C;"
        "}"
        );

    loginButton_ = new QPushButton("Already have an account? Sign In", cardFrame);
    loginButton_->setCursor(Qt::PointingHandCursor);
    loginButton_->setStyleSheet(
        "QPushButton {"
        "   background: transparent;"
        "   color: #272B3A;"
        "   border: none;"
        "   font-size: 13px;"
        "   margin-top: 4px;"
        "}"
        "QPushButton:hover {"
        "   text-decoration: underline;"
        "   color: #11131A;"
        "}"
        );

    cardLayout->addLayout(nameRowLayout);
    cardLayout->addWidget(email_);
    cardLayout->addWidget(username_);
    cardLayout->addWidget(password_);
    cardLayout->addWidget(confirmPassword_);
    cardLayout->addWidget(errorLabel_);
    cardLayout->addWidget(registerButton_, 0, Qt::AlignCenter);
    cardLayout->addWidget(loginButton_, 0, Qt::AlignCenter);

    outerLayout->addWidget(cardFrame);

    connect(registerButton_, &QPushButton::clicked, this, [this]() {
        emit registerRequested(
            firstName_->text(),
            lastName_->text(),
            email_->text(),
            username_->text(),
            password_->text(),
            confirmPassword_->text()
            );
    });

    connect(loginButton_, &QPushButton::clicked, this, [this]() {
        emit loginRequested();
    });
}

void RegisterPage::showError(const QString& message)
{
    errorLabel_->setText(message);
    errorLabel_->show();
}

void RegisterPage::clearError()
{
    errorLabel_->clear();
    errorLabel_->hide();
}
