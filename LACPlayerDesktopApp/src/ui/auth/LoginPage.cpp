#include "../../../includes/ui/auth/LoginPage.hpp"

#include <QVBoxLayout>
#include <QLineEdit>
#include <QPushButton>
#include <QLabel>
#include <QFrame>

LoginPage::LoginPage(QWidget *parent)
    : QWidget(parent)
{
    //setWindowTitle("LACPlayer - Login");

    //auto *outerLayout = new QVBoxLayout(this);
    //outerLayout->setAlignment(Qt::AlignCenter);

    //auto *cardFrame = new QFrame(this);
    //cardFrame->setObjectName("loginCard");
    //cardFrame->setFixedWidth(480);
    //cardFrame->setStyleSheet(R"(
    //    #loginCard {
    //       background-color: #C7C9D3;
    //       border-radius: 12px;
    //    }
    //    QLineEdit {
    //       background-color: #FFFFFF;
    //       color: #1D202C;
    //       border: 1px solid #000000;
    //       border-radius: 12px;
    //       padding: 13px 18px;
    //       font-size: 15px;
    //    }
    //    QLineEdit::placeholder {
    //       color: #757E93;
    //    }
    //    QLineEdit:focus {
    //       border: 1.5px solid #2b2d42;
    //    }
    //)");

    //auto *cardLayout = new QVBoxLayout(cardFrame);
    //cardLayout->setContentsMargins(42, 42, 42, 28);
    //cardLayout->setSpacing(18);

    //username_ = new QLineEdit(cardFrame);
    //username_->setPlaceholderText("Username");

    //password_ = new QLineEdit(cardFrame);
    //password_->setPlaceholderText("Password");
    //password_->setEchoMode(QLineEdit::Password);

    //errorLabel_ = new QLabel(cardFrame);
    //errorLabel_->setAlignment(Qt::AlignCenter);
    //errorLabel_->setWordWrap(true);
    //errorLabel_->setStyleSheet("color: #B00020; background: transparent; font-size: 13px;");
    //errorLabel_->hide();

    //loginButton_ = new QPushButton("Sign In", cardFrame);
    //loginButton_->setCursor(Qt::PointingHandCursor);
    //loginButton_->setFixedWidth(145);
    //loginButton_->setStyleSheet(R"(
    //    QPushButton {
    //       background-color: #2b2d42;
    //       color: #FFFFFF;
    //       border: none;
    //       border-radius: 10px;
    //       padding: 11px 24px;
    //       font-size: 16px;
    //    }
        //QPushButton:hover {
        //   background-color: #353B4F;
        //}
        //QPushButton:pressed {
        //   background-color: #1D202C;
        //}
    //)");

    //registerButton_ = new QPushButton("Don't have an account? Create one", cardFrame);
    //registerButton_->setCursor(Qt::PointingHandCursor);
    registerButton_->setStyleSheet(R"(
        QPushButton {
           background: transparent;
           color: #272B3A;
           border: none;
           font-size: 13px;
           margin-top: 4px;
        }
        QPushButton:hover {
           text-decoration: underline;
           color: #11131A;
        }
    )");

    //cardLayout->addWidget(username_);
    //cardLayout->addWidget(password_);
    //cardLayout->addWidget(errorLabel_);
    //cardLayout->addWidget(loginButton_, 0, Qt::AlignCenter);
    //cardLayout->addWidget(registerButton_, 0, Qt::AlignCenter);

    //outerLayout->addWidget(cardFrame);

    //connect(loginButton_, &QPushButton::clicked, this, [this]() {
    //    emit loginRequested(
    //        username_->text(),
    //        password_->text()
    //        );
    //});

    connect(registerButton_, &QPushButton::clicked, this, [this]() {
        emit registerRequested();
    });
}

//void LoginPage::showError(const QString& message)
//{
//    errorLabel_->setText(message);
//    errorLabel_->show();
//}

//void LoginPage::clearError()
//{
//    errorLabel_->clear();
//    errorLabel_->hide();
//}
