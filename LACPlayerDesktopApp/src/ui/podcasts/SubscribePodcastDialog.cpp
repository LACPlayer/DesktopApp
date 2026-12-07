#include "../../../includes/ui/podcasts/SubscribePodcastDialog.hpp"

#include <QLineEdit>
#include <QPushButton>
#include <QLabel>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFormLayout>
#include <QMessageBox>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QPixmap>
#include <QUrl>
#include <QDesktopServices>
#include <QRegularExpression>

SubscribePodcastDialog::SubscribePodcastDialog(QWidget *parent)
    : QDialog(parent)
{
    setWindowTitle("Subscribe to Podcast");
    setMinimumWidth(500);
    setMinimumHeight(500);

    QVBoxLayout *mainLayout = new QVBoxLayout(this);

    QLabel *headingLabel = new QLabel("Subscribe to a podcast");
    headingLabel->setStyleSheet(
        "font-size: 22px;"
        "font-weight: bold;"
    );

    QLabel *instructionLabel = new QLabel(
        "Enter the RSS feed URL of the podcast you want to follow."
    );

    urlInput_ = new QLineEdit(this);
    urlInput_->setPlaceholderText("https://example.com/feed.xml");

    checkButton_ = new QPushButton("Check RSS Feed", this);

    QHBoxLayout *urlLayout = new QHBoxLayout();
    urlLayout->addWidget(urlInput_);
    urlLayout->addWidget(checkButton_);

    statusLabel_ = new QLabel(this);
    statusLabel_->setWordWrap(true);

    coverLabel_ = new QLabel(this);
    coverLabel_->setFixedSize(140, 140);
    coverLabel_->setAlignment(Qt::AlignCenter);
    coverLabel_->setStyleSheet(
        "background-color: #252525;"
        "border-radius: 8px;"
    );

    titleLabel_ = new QLabel("Podcast title");
    titleLabel_->setWordWrap(true);
    titleLabel_->setStyleSheet(
        "font-size: 18px;"
        "font-weight: bold;"
    );

    authorLabel_ = new QLabel();
    descriptionLabel_ = new QLabel();
    descriptionLabel_->setWordWrap(true);

    episodesLabel_ = new QLabel();

    QVBoxLayout *previewLayout = new QVBoxLayout();

    previewLayout->addWidget(coverLabel_);
    previewLayout->addWidget(titleLabel_);
    previewLayout->addWidget(authorLabel_);
    previewLayout->addWidget(descriptionLabel_);
    previewLayout->addWidget(episodesLabel_);

    subscribeButton_ = new QPushButton("Subscribe");
    subscribeButton_->setEnabled(false);

    QPushButton *cancelButton = new QPushButton("Cancel");

    QHBoxLayout *buttonsLayout = new QHBoxLayout();
    buttonsLayout->addStretch();
    buttonsLayout->addWidget(cancelButton);
    buttonsLayout->addWidget(subscribeButton_);

    mainLayout->addWidget(headingLabel);
    mainLayout->addWidget(instructionLabel);
    mainLayout->addLayout(urlLayout);
    mainLayout->addWidget(statusLabel_);
    mainLayout->addLayout(previewLayout);
    mainLayout->addStretch();
    mainLayout->addLayout(buttonsLayout);

    connect(checkButton_, &QPushButton::clicked, this, &SubscribePodcastDialog::checkFeed);
    connect(subscribeButton_, &QPushButton::clicked, this, &QDialog::accept);
    connect(cancelButton, &QPushButton::clicked, this, &QDialog::reject);
    connect( &networkManager_, &QNetworkAccessManager::finished, this, &SubscribePodcastDialog::handleFeedDownloaded);

    resetPreview();
}

PodcastFeed SubscribePodcastDialog::podcastFeed() const
{
    return podcastFeed_;
}

void SubscribePodcastDialog::checkFeed()
{
    const QUrl feedUrl(urlInput_->text().trimmed());

    if (!feedUrl.isValid()
        || (feedUrl.scheme() != "http" && feedUrl.scheme() != "https")
        || feedUrl.host().isEmpty()) {
        QMessageBox::warning(
            this,
            "Invalid URL",
            "Please enter a valid HTTP or HTTPS RSS URL."
        );
        return;
    }

    resetPreview();

    checkButton_->setEnabled(false);
    subscribeButton_->setEnabled(false);

    statusLabel_->setText("Downloading RSS feed...");

    QNetworkRequest request(feedUrl);

    request.setHeader(
        QNetworkRequest::UserAgentHeader,
        "LACPlayer/1.0"
    );

    networkManager_.get(request);
}

void SubscribePodcastDialog::handleFeedDownloaded(QNetworkReply *reply)
{
    checkButton_->setEnabled(true);

    if (reply->error() != QNetworkReply::NoError) {
        statusLabel_->setText(
            "Download failed: " + reply->errorString()
        );
        reply->deleteLater();
        return;
    }

    const QByteArray xmlData = reply->readAll();
    const QUrl finalUrl = reply->url();

    reply->deleteLater();

    PodcastFeed parsedFeed;
    QString errorMessage;

    if (!parser_.parse(xmlData, parsedFeed, &errorMessage)) {
        statusLabel_->setText(
            "Unable to read RSS feed: " + errorMessage
        );
        return;
    }

    parsedFeed.feedUrl = finalUrl.toString();
    podcastFeed_ = parsedFeed;

    displayFeedPreview();

    subscribeButton_->setEnabled(true);
    statusLabel_->setText("RSS feed successfully loaded.");
}

void SubscribePodcastDialog::displayFeedPreview()
{
    titleLabel_->setText(podcastFeed_.title);

    authorLabel_->setText(
        podcastFeed_.author.isEmpty()
            ? "Unknown author"
            : "By " + podcastFeed_.author
    );

    descriptionLabel_->setText(
        podcastFeed_.description.isEmpty()
            ? "No description available."
            : podcastFeed_.description
    );

    episodesLabel_->setText(
        QString("%1 episodes found").arg(podcastFeed_.episodes.size())
    );

    if (!podcastFeed_.imageUrl.isEmpty()) {
        downloadCoverImage(podcastFeed_.imageUrl);
    }
}

void SubscribePodcastDialog::downloadCoverImage(const QString &imageUrl)
{
    QUrl url(imageUrl);

    if (!url.isValid()
        || (url.scheme() != "http" && url.scheme() != "https")) {
        return;
    }

    QNetworkRequest request(url);

    request.setHeader(
        QNetworkRequest::UserAgentHeader,
        "LACPlayer/1.0"
    );

    QNetworkReply *reply = networkManager_.get(request);

    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        if (reply->error() == QNetworkReply::NoError) {
            QPixmap cover;
            if (cover.loadFromData(reply->readAll())) {
                coverLabel_->setPixmap(
                    cover.scaled(coverLabel_->size(), Qt::KeepAspectRatio, Qt::SmoothTransformation)
                );
            }
        }
        reply->deleteLater();
    });
}

void SubscribePodcastDialog::resetPreview()
{
    titleLabel_->setText("Podcast title");
    authorLabel_->clear();
    descriptionLabel_->clear();
    episodesLabel_->clear();
    coverLabel_->clear();

    podcastFeed_ = PodcastFeed();

    subscribeButton_->setEnabled(false);
}
