#include "../../../includes/ui/podcasts/PodcastsPage.hpp"
#include "../../../includes/ui/common/SideBar.hpp"
#include "../../../includes/ui/podcasts/SubscribePodcastDialog.hpp"

#include <QPushButton>
#include <QGridLayout>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QScrollArea>
#include <QMessageBox>
#include <QFrame>
#include <QLayoutItem>
#include <QCursor>
#include <QSizePolicy>

PodcastsPage::PodcastsPage(QSqlDatabase &database, QWidget *parent)
    : QWidget(parent),
      podcastManager_(database)
{
    setupUI();
    loadPodcasts();
}

void PodcastsPage::setupUI()
{
    auto *rootLayout = new QHBoxLayout(this);
    rootLayout->setContentsMargins(0, 0, 0, 0);
    rootLayout->setSpacing(0);

    sidebar_ = new Sidebar(this);

    connect(sidebar_, &Sidebar::navigationRequested, this, &PodcastsPage::navigationRequested);
    connect(sidebar_, &Sidebar::profileRequested, this, &PodcastsPage::profileRequested);
    connect(sidebar_, &Sidebar::logoutRequested, this, &PodcastsPage::logoutRequested);

    sidebar_->setActiveSection("Podcasts");

    rootLayout->addWidget(sidebar_);

    auto *pageScrollArea = new QScrollArea(this);

    pageScrollArea->setWidgetResizable(true);
    pageScrollArea->setFrameShape(QFrame::NoFrame);
    pageScrollArea->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    pageScrollArea->setStyleSheet(R"(
        QScrollArea {
            background-color: #1D202C;
            border: none;
        }
        QScrollBar:vertical {
            background: #1D202C;
            width: 8px;
            margin: 0px;
        }
        QScrollBar::handle:vertical {
            background: #353B4F;
            border-radius: 4px;
            min-height: 24px;
        }
        QScrollBar::handle:vertical:hover {
            background: #757E93;
        }
        QScrollBar::add-line:vertical,
        QScrollBar::sub-line:vertical {
            height: 0px;
        }
    )");

    auto *contentWidget = new QWidget();
    contentWidget->setObjectName("podcastsContent");
    contentWidget->setStyleSheet(R"(
        QWidget#podcastsContent {
            background-color: #1D202C;
            color: #C7C9D3;
            font-family: Arial;
        }
        QLabel#pageTitle {
            font-size: 28px;
            font-weight: 700;
            color: #FFFFFF;
            background: transparent;
        }
        QLabel#pageSubtitle {
            font-size: 13px;
            color: #757E93;
            background: transparent;
        }
        QLabel#sectionTitle {
            font-size: 18px;
            font-weight: 600;
            color: #FFFFFF;
            background: transparent;
        }
        QLabel#podcastCount {
            font-size: 12px;
            color: #757E93;
            background: transparent;
        }
        QPushButton {
            background-color: #757E93;
            color: #FFFFFF;
            border: none;
            border-radius: 10px;
            padding: 10px 18px;
            font-size: 12px;
            font-weight: 700;
        }
        QPushButton:hover {
            background-color: #898ea7;
        }
        QPushButton:pressed {
            background-color: #616777;
            color: #FFFFFF;
        }
        QFrame#podcastCard {
            background-color: #2b2d42;
            border: 1px solid #353B4F;
            border-radius: 10px;
        }
        QFrame#podcastCard:hover {
            background-color: #353B4F;
            border: 1px solid #757E93;
        }
    )");

    auto *mainLayout = new QVBoxLayout(contentWidget);
    mainLayout->setContentsMargins(36, 32, 36, 36);
    mainLayout->setSpacing(24);

    auto *headerLayout = new QHBoxLayout();
    headerLayout->setSpacing(12);

    auto *titleBox = new QVBoxLayout();
    titleBox->setSpacing(5);

    auto *titleLabel = new QLabel("Podcasts", contentWidget);
    titleLabel->setObjectName("pageTitle");

    titleBox->addWidget(titleLabel);

    subscribeButton_ = new QPushButton(
        "Subscribe to Podcast",
        contentWidget
    );
    subscribeButton_->setCursor(Qt::PointingHandCursor);
    subscribeButton_->setFixedSize(190, 38);

    connect(subscribeButton_, &QPushButton::clicked, this, &PodcastsPage::subscribeToPodcast);

    headerLayout->addLayout(titleBox);
    headerLayout->addStretch(1);
    headerLayout->addWidget(subscribeButton_);

    mainLayout->addLayout(headerLayout);

    auto *sectionTitle = new QLabel("Your Library", contentWidget);

    sectionTitle->setObjectName("sectionTitle");

    mainLayout->addWidget(sectionTitle);
    podcastCountLabel_ = new QLabel("0 podcasts", contentWidget);
    podcastCountLabel_->setObjectName("podcastCount");
    mainLayout->addWidget(podcastCountLabel_);

    podcastContainer_ = new QWidget(contentWidget);
    podcastContainer_->setStyleSheet(
        "background-color: #1D202C;"
    );

    podcastContainer_->setSizePolicy(
        QSizePolicy::Preferred,
        QSizePolicy::Minimum
    );

    podcastGrid_ = new QGridLayout(podcastContainer_);
    podcastGrid_->setContentsMargins(0, 5, 0, 5);
    podcastGrid_->setAlignment(Qt::AlignTop | Qt::AlignLeft);
    podcastGrid_->setHorizontalSpacing(18);
    podcastGrid_->setVerticalSpacing(22);

    mainLayout->addWidget(podcastContainer_);
    mainLayout->addStretch(1);

    pageScrollArea->setWidget(contentWidget);
    rootLayout->addWidget(pageScrollArea, 1);
}

void PodcastsPage::subscribeToPodcast()
{
    SubscribePodcastDialog dialog(this);

    if (dialog.exec() != QDialog::Accepted) {
        return;
    }

    const PodcastFeed feed = dialog.podcastFeed();
    QString errorMessage;

    if (!podcastManager_.subscribePodcast(feed, &errorMessage)) {
        QMessageBox::warning(
            this,
            "Subscription failed",
            errorMessage
        );
        return;
    }

    QMessageBox::information(
        this,
        "Subscription successful",
        "You are now subscribed to " + feed.title + "."
    );

    loadPodcasts();
}

void PodcastsPage::loadPodcasts()
{
    displayPodcasts();
}

void PodcastsPage::displayPodcasts()
{
    while (QLayoutItem *item = podcastGrid_->takeAt(0)) {
        if (item->widget()) {
            item->widget()->deleteLater();
        }
        delete item;
    }

    QString errorMessage;

    const QList<PodcastFeed> podcasts = podcastManager_.getPodcasts(&errorMessage);

    if (!errorMessage.isEmpty()) {
        QMessageBox::warning(
            this,
            "Database error",
            errorMessage
        );
        return;
    }

    podcastCountLabel_->setText(
        QString("%1 podcasts").arg(podcasts.size())
    );

    if (podcasts.isEmpty()) {
        auto *emptyLabel = new QLabel(
            "Your podcast library is empty.\n"
            "Subscribe to a podcast to get started.",
            podcastContainer_
        );

        emptyLabel->setAlignment(Qt::AlignCenter);
        emptyLabel->setMinimumHeight(200);
        emptyLabel->setStyleSheet(R"(
            QLabel {
                color: #757E93;
                font-size: 14px;
                background: transparent;
            }
        )");

        podcastGrid_->addWidget(emptyLabel, 0, 0, 1, 4);
        return;
    }

    const int columns = 4;

    for (int i = 0; i < podcasts.size(); ++i) {
        const PodcastFeed &podcast = podcasts.at(i);

        auto *card = new QFrame(podcastContainer_);
        card->setObjectName("podcastCard");
        card->setFixedSize(190, 150);

        auto *cardLayout = new QVBoxLayout(card);
        cardLayout->setContentsMargins(12, 12, 12, 12);
        cardLayout->setSpacing(8);

        auto *iconLabel = new QLabel("🎙", card);
        iconLabel->setAlignment(Qt::AlignCenter);
        iconLabel->setStyleSheet(R"(
            QLabel {
                font-size: 42px;
                background: transparent;
            }
        )");

        auto *nameLabel = new QLabel(podcast.title, card);
        nameLabel->setAlignment(Qt::AlignCenter);
        nameLabel->setWordWrap(true);
        nameLabel->setStyleSheet(R"(
            QLabel {
                font-size: 13px;
                font-weight: 700;
                color: #FFFFFF;
                background: transparent;
            }
        )");

        auto *authorLabel = new QLabel(
            podcast.author.isEmpty() ? "Unknown author" : podcast.author,
            card
        );
        authorLabel->setAlignment(Qt::AlignCenter);
        authorLabel->setStyleSheet(R"(
            QLabel {
                font-size: 11px;
                color: #757E93;
                background: transparent;
            }
        )");

        auto *episodesLabel = new QLabel(
            QString("%1 episodes").arg(podcast.episodes.size()),
            card
        );
        episodesLabel->setAlignment(Qt::AlignCenter);
        episodesLabel->setStyleSheet(R"(
            QLabel {
                font-size: 11px;
                color: #757E93;
                background: transparent;
            }
        )");

        cardLayout->addStretch(1);
        cardLayout->addWidget(iconLabel);
        cardLayout->addWidget(nameLabel);
        cardLayout->addWidget(authorLabel);
        cardLayout->addWidget(episodesLabel);
        cardLayout->addStretch(1);

        const int row = i / columns;
        const int column = i % columns;

        podcastGrid_->addWidget(card, row, column);
    }
}

void PodcastsPage::setActiveSection(const QString &section)
{
    if (sidebar_) {
        sidebar_->setActiveSection(section);
    }
}
