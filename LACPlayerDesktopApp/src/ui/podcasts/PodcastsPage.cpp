#include "../../../includes/ui/podcasts/PodcastsPage.hpp"

#include "../../../includes/ui/common/SideBar.hpp"

#include <QWidget>
#include <QFrame>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGridLayout>
#include <QScrollArea>
#include <QMessageBox>

struct Podcast {
    QString title;
    QString category;
    QString description;
    QString episodes;
};

PodcastsPage::PodcastsPage(QWidget *parent)
    : QWidget(parent),
      sidebar_(new Sidebar(this)),
      podcastsGrid_(nullptr)
{
    setupUI();

    connect(sidebar_, &Sidebar::navigationRequested, this, &PodcastsPage::navigationRequested);
    connect(sidebar_, &Sidebar::profileRequested, this, &PodcastsPage::profileRequested);
    connect(sidebar_, &Sidebar::logoutRequested,this, &PodcastsPage::logoutRequested);
}

void PodcastsPage::setupUI()
{
    auto *mainLayout = new QHBoxLayout(this);
    mainLayout->setContentsMargins(0, 0, 0, 0);
    mainLayout->setSpacing(0);

    mainLayout->addWidget(sidebar_);

    auto *contentWidget = new QWidget(this);
    contentWidget->setStyleSheet(
        "background-color: #1D202C;"
    );

    auto *contentLayout = new QVBoxLayout(contentWidget);
    contentLayout->setContentsMargins(35, 30, 35, 30);
    contentLayout->setSpacing(22);

    auto *headerLayout = new QHBoxLayout();

    auto *title = new QLabel("Podcasts");
    title->setStyleSheet(
        "color: white;"
        "font-size: 30px;"
        "font-weight: bold;"
    );

    auto *addButton = new QPushButton("Subscribe to Podcast");
    addButton->setCursor(Qt::PointingHandCursor);
    addButton->setStyleSheet(R"(
        QPushButton {
            background-color: #757E93;
            color: white;
            border: none;
            border-radius: 8px;
            padding: 10px 18px;
            font-size: 14px;
            font-weight: bold;
        }
        QPushButton:hover {
            background-color: #8992A8;
        }
    )");

    connect(addButton, &QPushButton::clicked, this, [this]() {
        QMessageBox::information(
            this,
            "Subscribe to Podcast",
            "RSS podcast subscription will be implemented later."
        );
    });

    headerLayout->addWidget(title);
    headerLayout->addStretch();
    headerLayout->addWidget(addButton);

    contentLayout->addLayout(headerLayout);

    auto *subtitle = new QLabel("Discover and listen to your favorite podcasts.");

    subtitle->setStyleSheet(
        "color: #A0A7B8;"
        "font-size: 14px;"
    );

    contentLayout->addWidget(subtitle);

    auto *sectionTitle = new QLabel("Your Podcasts");
    sectionTitle->setStyleSheet(
        "color: white;"
        "font-size: 20px;"
        "font-weight: bold;"
    );

    contentLayout->addWidget(sectionTitle);

    auto *scrollArea = new QScrollArea(this);
    scrollArea->setWidgetResizable(true);
    scrollArea->setFrameShape(QFrame::NoFrame);
    scrollArea->setStyleSheet(R"(
        QScrollArea {
            background: transparent;
            border: none;
        }
        QScrollBar:vertical {
            background: #1D202C;
            width: 8px;
        }
        QScrollBar::handle:vertical {
            background: #353B4F;
            border-radius: 4px;
        }
    )");

    auto *gridWidget = new QWidget();
    podcastsGrid_ = new QGridLayout(gridWidget);
    podcastsGrid_->setContentsMargins(0, 5, 10, 10);
    podcastsGrid_->setHorizontalSpacing(20);
    podcastsGrid_->setVerticalSpacing(20);

    scrollArea->setWidget(gridWidget);
    contentLayout->addWidget(scrollArea);

    mainLayout->addWidget(contentWidget, 1);

    displayPodcasts();
}

void PodcastsPage::displayPodcasts()
{
    const QList<Podcast> podcasts = {
        {
            "The Daily",
            "News",
            "A daily briefing on the biggest stories.",
            "245 episodes"
        },
        {
            "TED Talks Daily",
            "Education",
            "Ideas and conversations worth sharing.",
            "180 episodes"
        },
        {
            "Science Vs",
            "Science",
            "Separating facts from fiction.",
            "96 episodes"
        },
        {
            "The Tech Podcast",
            "Technology",
            "The latest news from the world of technology.",
            "72 episodes"
        },
        {
            "History Extra",
            "History",
            "Stories and conversations from the past.",
            "130 episodes"
        }
    };

    int columns = 3;

    for (int i = 0; i < podcasts.size(); ++i) {
        const Podcast &podcast = podcasts[i];

        auto *card = new QFrame();
        card->setMinimumSize(220, 245);
        card->setStyleSheet(
            "QFrame {"
            "background-color: #2b2d42;"
            "border: 1px solid #353B4F;"
            "border-radius: 12px;"
            "}"
        );

        auto *cardLayout = new QVBoxLayout(card);
        cardLayout->setContentsMargins(18, 18, 18, 18);
        cardLayout->setSpacing(10);

        auto *podcastTitle = new QLabel(podcast.title);
        podcastTitle->setWordWrap(true);
        podcastTitle->setStyleSheet(
            "color: white;"
            "font-size: 16px;"
            "font-weight: bold;"
            "border: none;"
            "background: transparent;"
        );

        auto *category = new QLabel(podcast.category);
        category->setStyleSheet(
            "color: #9BA4B8;"
            "font-size: 12px;"
            "border: none;"
            "background: transparent;"
        );

        auto *description = new QLabel(podcast.description);
        description->setWordWrap(true);
        description->setStyleSheet(
            "color: #C0C5D0;"
            "font-size: 12px;"
            "border: none;"
            "background: transparent;"
        );

        auto *episodes = new QLabel(podcast.episodes);
        episodes->setStyleSheet(
            "color: #8992A8;"
            "font-size: 11px;"
            "border: none;"
            "background: transparent;"
        );

        cardLayout->addWidget(podcastTitle);
        cardLayout->addWidget(category);
        cardLayout->addWidget(description);
        cardLayout->addStretch();
        cardLayout->addWidget(episodes);

        podcastsGrid_->addWidget(
            card,
            i / columns,
            i % columns
        );
    }
}

void PodcastsPage::setActiveSection(const QString &section)
{
    sidebar_->setActiveSection(section);
}
