#include "../../../includes/ui/series/SeriesPage.hpp"

#include "../../../includes/ui/common/SideBar.hpp"

#include <QPushButton>
#include <QGridLayout>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QScrollArea>
#include <QFrame>
#include <QSizePolicy>

SeriesPage::SeriesPage(QWidget *parent)
    : QWidget(parent)
{
    setupUI();
    displaySeries();
}

void SeriesPage::setupUI()
{
    auto *rootLayout = new QHBoxLayout(this);
    rootLayout->setContentsMargins(0, 0, 0, 0);
    rootLayout->setSpacing(0);

    sidebar_ = new Sidebar(this);

    connect(sidebar_, &Sidebar::navigationRequested, this, &SeriesPage::navigationRequested);
    connect(sidebar_, &Sidebar::profileRequested, this, &SeriesPage::profileRequested);
    connect(sidebar_, &Sidebar::logoutRequested, this, &SeriesPage::logoutRequested);

    sidebar_->setActiveSection("Series");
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
    contentWidget->setObjectName("seriesContent");

    contentWidget->setStyleSheet(R"(
        QWidget#seriesContent {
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

        QLabel#seriesCount {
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

        QFrame#seriesCard {
            background-color: #2b2d42;
            border: 1px solid #353B4F;
            border-radius: 10px;
        }

        QFrame#seriesCard:hover {
            background-color: #353B4F;
            border: 1px solid #757E93;
        }
    )");

    auto *mainLayout = new QVBoxLayout(contentWidget);
    mainLayout->setContentsMargins(36, 32, 36, 36);
    mainLayout->setSpacing(24);

    auto *headerLayout = new QHBoxLayout();

    auto *titleLabel = new QLabel("Series", contentWidget);
    titleLabel->setObjectName("pageTitle");

    addSeriesButton_ = new QPushButton("Add Series", contentWidget);
    addSeriesButton_->setCursor(Qt::PointingHandCursor);
    addSeriesButton_->setFixedSize(130, 38);

    headerLayout->addWidget(titleLabel);
    headerLayout->addStretch(1);
    headerLayout->addWidget(addSeriesButton_);

    mainLayout->addLayout(headerLayout);

    auto *sectionTitle = new QLabel("Your Library", contentWidget);
    sectionTitle->setObjectName("sectionTitle");

    mainLayout->addWidget(sectionTitle);

    seriesCountLabel_ = new QLabel("0 series", contentWidget);
    seriesCountLabel_->setObjectName("seriesCount");

    mainLayout->addWidget(seriesCountLabel_);

    seriesContainer_ = new QWidget(contentWidget);
    seriesContainer_->setStyleSheet(
        "background-color: #1D202C;"
    );

    seriesContainer_->setSizePolicy(
        QSizePolicy::Preferred,
        QSizePolicy::Minimum
    );

    seriesGrid_ = new QGridLayout(seriesContainer_);
    seriesGrid_->setContentsMargins(0, 5, 0, 5);
    seriesGrid_->setAlignment(Qt::AlignTop | Qt::AlignLeft);
    seriesGrid_->setHorizontalSpacing(18);
    seriesGrid_->setVerticalSpacing(22);

    mainLayout->addWidget(seriesContainer_);
    mainLayout->addStretch(1);

    pageScrollArea->setWidget(contentWidget);
    rootLayout->addWidget(pageScrollArea, 1);
}

void SeriesPage::displaySeries()
{
    struct Series {
        QString title;
        QString seasons;
    };

    const QList<Series> seriesList = {
        {"Breaking Bad", "5 Seasons"},
        {"Stranger Things", "4 Seasons"},
        {"The Last of Us", "1 Season"},
        {"Dark", "3 Seasons"},
        {"Game of Thrones", "8 Seasons"},
        {"The Walking Dead", "11 Seasons"}
    };

    seriesCountLabel_->setText(
        QString("%1 series").arg(seriesList.size())
    );

    const int columns = 4;

    for (int i = 0; i < seriesList.size(); ++i) {
        const Series &series = seriesList.at(i);

        auto *card = new QFrame(seriesContainer_);
        card->setObjectName("seriesCard");
        card->setFixedSize(190, 150);

        auto *cardLayout = new QVBoxLayout(card);
        cardLayout->setContentsMargins(12, 12, 12, 12);
        cardLayout->setSpacing(8);

        auto *iconLabel = new QLabel("📺", card);
        iconLabel->setAlignment(Qt::AlignCenter);
        iconLabel->setStyleSheet(
            "font-size: 42px; background: transparent;"
        );

        auto *nameLabel = new QLabel(series.title, card);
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

        auto *seasonLabel = new QLabel(series.seasons, card);
        seasonLabel->setAlignment(Qt::AlignCenter);
        seasonLabel->setStyleSheet(R"(
            QLabel {
                font-size: 11px;
                color: #757E93;
                background: transparent;
            }
        )");

        cardLayout->addStretch(1);
        cardLayout->addWidget(iconLabel);
        cardLayout->addWidget(nameLabel);
        cardLayout->addWidget(seasonLabel);
        cardLayout->addStretch(1);

        const int row = i / columns;
        const int column = i % columns;

        seriesGrid_->addWidget(card, row, column);
    }
}

void SeriesPage::setActiveSection(const QString &section)
{
    if (sidebar_) {
        sidebar_->setActiveSection(section);
    }
}
