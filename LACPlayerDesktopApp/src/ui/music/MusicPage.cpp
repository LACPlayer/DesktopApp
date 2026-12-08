#include "../../../includes/ui/music/MusicPage.hpp"

#include "../../../includes/ui/common/SideBar.hpp"

#include <QPushButton>
#include <QGridLayout>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QScrollArea>
#include <QFrame>
#include <QSizePolicy>

MusicPage::MusicPage(QWidget *parent)
    : QWidget(parent)
{
    setupUI();
    displayMusic();
}

void MusicPage::setupUI()
{
    auto *rootLayout = new QHBoxLayout(this);
    rootLayout->setContentsMargins(0, 0, 0, 0);
    rootLayout->setSpacing(0);

    sidebar_ = new Sidebar(this);

    connect(sidebar_, &Sidebar::navigationRequested, this, &MusicPage::navigationRequested);
    connect(sidebar_, &Sidebar::profileRequested, this, &MusicPage::profileRequested);
    connect(sidebar_, &Sidebar::logoutRequested, this, &MusicPage::logoutRequested);

    sidebar_->setActiveSection("Music");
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
    contentWidget->setObjectName("musicContent");

    contentWidget->setStyleSheet(R"(
        QWidget#musicContent {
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

        QLabel#sectionTitle {
            font-size: 18px;
            font-weight: 600;
            color: #FFFFFF;
            background: transparent;
        }

        QLabel#musicCount {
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

        QFrame#musicCard {
            background-color: #2b2d42;
            border: 1px solid #353B4F;
            border-radius: 10px;
        }

        QFrame#musicCard:hover {
            background-color: #353B4F;
            border: 1px solid #757E93;
        }
    )");

    auto *mainLayout = new QVBoxLayout(contentWidget);
    mainLayout->setContentsMargins(36, 32, 36, 36);
    mainLayout->setSpacing(24);

    auto *headerLayout = new QHBoxLayout();

    auto *titleLabel = new QLabel("Music", contentWidget);
    titleLabel->setObjectName("pageTitle");

    addMusicButton_ = new QPushButton("Add Music", contentWidget);
    addMusicButton_->setCursor(Qt::PointingHandCursor);
    addMusicButton_->setFixedSize(130, 38);

    headerLayout->addWidget(titleLabel);
    headerLayout->addStretch(1);
    headerLayout->addWidget(addMusicButton_);

    mainLayout->addLayout(headerLayout);

    auto *sectionTitle = new QLabel("Your Library", contentWidget);
    sectionTitle->setObjectName("sectionTitle");

    mainLayout->addWidget(sectionTitle);

    musicCountLabel_ = new QLabel("0 tracks", contentWidget);
    musicCountLabel_->setObjectName("musicCount");

    mainLayout->addWidget(musicCountLabel_);

    musicContainer_ = new QWidget(contentWidget);

    musicContainer_->setStyleSheet(
        "background-color: #1D202C;"
    );

    musicContainer_->setSizePolicy(
        QSizePolicy::Preferred,
        QSizePolicy::Minimum
    );

    musicGrid_ = new QGridLayout(musicContainer_);
    musicGrid_->setContentsMargins(0, 5, 0, 5);
    musicGrid_->setAlignment(Qt::AlignTop | Qt::AlignLeft);
    musicGrid_->setHorizontalSpacing(18);
    musicGrid_->setVerticalSpacing(22);

    mainLayout->addWidget(musicContainer_);
    mainLayout->addStretch(1);

    pageScrollArea->setWidget(contentWidget);
    rootLayout->addWidget(pageScrollArea, 1);
}

void MusicPage::displayMusic()
{
    struct Track {
        QString title;
        QString artist;
        QString duration;
    };

    const QList<Track> tracks = {
        {"Blinding Lights", "The Weeknd", "3:20"},
        {"Starboy", "The Weeknd", "3:50"},
        {"As It Was", "Harry Styles", "2:47"},
        {"Another Love", "Tom Odell", "4:04"},
        {"Flowers", "Miley Cyrus", "3:20"},
        {"Perfect", "Ed Sheeran", "4:23"},
        {"Someone You Loved", "Lewis Capaldi", "3:02"},
        {"Yellow", "Coldplay", "4:26"}
    };

    musicCountLabel_->setText(
        QString("%1 tracks").arg(tracks.size())
    );

    const int columns = 4;

    for (int i = 0; i < tracks.size(); ++i) {
        const Track &track = tracks.at(i);

        auto *card = new QFrame(musicContainer_);
        card->setObjectName("musicCard");
        card->setFixedSize(190, 150);

        auto *cardLayout = new QVBoxLayout(card);
        cardLayout->setContentsMargins(12, 12, 12, 12);
        cardLayout->setSpacing(8);

        auto *iconLabel = new QLabel("♫", card);
        iconLabel->setAlignment(Qt::AlignCenter);
        iconLabel->setStyleSheet(
            "font-size: 42px; color: #FFFFFF; background: transparent;"
        );

        auto *titleLabel = new QLabel(track.title, card);
        titleLabel->setAlignment(Qt::AlignCenter);
        titleLabel->setWordWrap(true);
        titleLabel->setStyleSheet(R"(
            QLabel {
                font-size: 13px;
                font-weight: 700;
                color: #FFFFFF;
                background: transparent;
            }
        )");

        auto *artistLabel = new QLabel(
            track.artist + " • " + track.duration,
            card
        );

        artistLabel->setAlignment(Qt::AlignCenter);
        artistLabel->setStyleSheet(R"(
            QLabel {
                font-size: 11px;
                color: #757E93;
                background: transparent;
            }
        )");

        cardLayout->addStretch(1);
        cardLayout->addWidget(iconLabel);
        cardLayout->addWidget(titleLabel);
        cardLayout->addWidget(artistLabel);
        cardLayout->addStretch(1);

        const int row = i / columns;
        const int column = i % columns;

        musicGrid_->addWidget(card, row, column);
    }
}

void MusicPage::setActiveSection(const QString &section)
{
    if (sidebar_) {
        sidebar_->setActiveSection(section);
    }
}
