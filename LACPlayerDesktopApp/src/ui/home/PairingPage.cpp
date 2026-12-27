#include "../../../includes/ui/home/PairingPage.hpp"
#include "../../../includes/core/PairingManager.hpp"

#include <QVBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QTimer>

PairingPage::PairingPage(PairingManager &pairingManager,
                             QWidget *parent)
    : QDialog(parent),
      pairingManager_(pairingManager)
{
    //setWindowTitle("Join Remote");
    //setFixedSize(380, 300);
    //setModal(true);

    //setupUI();

    //timer_ = new QTimer(this);

    connect(timer_, &QTimer::timeout, this, &PairingPage::updateCountdown);
    connect(regenerateButton_, &QPushButton::clicked, this, &PairingPage::regenerateCode);

    regenerateCode();
    //timer_->start(1000);
}

void PairingPage::setupUI()
{
    //setStyleSheet(R"(
        //QDialog {
        //    background-color: #1D202C;
        //}

        //QLabel {
        //    color: #FFFFFF;
        //    background: transparent;
        //}

        //QPushButton {
            //background-color: #757E93;
            //color: white;
            //border: none;
            //border-radius: 8px;
            //padding: 10px 18px;
            //font-weight: 600;
        //}

        //QPushButton:hover {
        //    background-color: #898ea7;
        //}

        //QPushButton:disabled {
        //    background-color: #353B4F;
        //    color: #898ea7;
        //}
    //)");

    //auto *layout = new QVBoxLayout(this);
    //layout->setContentsMargins(28, 24, 28, 24);
    //layout->setSpacing(16);

    //auto *titleLabel = new QLabel("Connect your mobile device", this);
    //titleLabel->setAlignment(Qt::AlignCenter);
    //titleLabel->setStyleSheet(
    //    "font-size: 18px; font-weight: 700;"
    //);

    //auto *descriptionLabel = new QLabel(
    //    "Enter this code on your mobile application.",
    //    this
    //);
    //descriptionLabel->setAlignment(Qt::AlignCenter);
    //descriptionLabel->setWordWrap(true);
    //descriptionLabel->setStyleSheet(
        //"font-size: 12px; color: #C7C9D3;"
    //);

    //codeLabel_ = new QLabel(this);
    //codeLabel_->setAlignment(Qt::AlignCenter);
    //codeLabel_->setStyleSheet(R"(
    //    QLabel {
            //background-color: #2b2d42;
            //border: 1px solid #353B4F;
            //border-radius: 12px;
            //font-size: 34px;
            //font-weight: 700;
            //letter-spacing: 8px;
            //padding: 18px;
    //    }
    //)");

    //countdownLabel_ = new QLabel(this);
    //countdownLabel_->setAlignment(Qt::AlignCenter);
    //countdownLabel_->setStyleSheet(
    //    "font-size: 13px; color: #C7C9D3;"
    //);

    //statusLabel_ = new QLabel(this);
    //statusLabel_->setAlignment(Qt::AlignCenter);
    //statusLabel_->setWordWrap(true);
    //statusLabel_->setStyleSheet(
    //    "font-size: 12px; color: #C7C9D3;"
    //);

    //regenerateButton_ = new QPushButton("Generate a new code", this);
    //regenerateButton_->setVisible(false);

    //auto *closeButton = new QPushButton("Close", this);

    //connect(closeButton, &QPushButton::clicked,
    //        this, &QDialog::reject);

    //layout->addWidget(titleLabel);
    //layout->addWidget(descriptionLabel);
    //layout->addWidget(codeLabel_);
    //layout->addWidget(countdownLabel_);
    //layout->addWidget(statusLabel_);
    //layout->addWidget(regenerateButton_);
    //layout->addStretch();
    //layout->addWidget(closeButton);
}

void PairingPage::regenerateCode()
{
    const QString code = pairingManager_.generateCode();

    codeLabel_->setText(code);
    codeLabel_->setVisible(true);

    statusLabel_->setText("Waiting for your mobile device...");
    countdownLabel_->setVisible(true);

    regenerateButton_->setVisible(false);

    updateCountdown();
}

void PairingPage::updateCountdown()
{
    const int remaining = pairingManager_.remainingSeconds();

    if (remaining <= 0) {
        codeLabel_->setText("------");
        countdownLabel_->setText("Code expired");
        statusLabel_->setText(
            "Generate a new code to try again."
        );

        regenerateButton_->setVisible(true);
        return;
    }

    const int minutes = remaining / 60;
    const int seconds = remaining % 60;

    countdownLabel_->setText(
        QString("Expires in %1:%2")
            .arg(minutes)
            .arg(seconds, 2, 10, QChar('0'))
    );
}
