#include "../../../includes/core/SerieManager.hpp"
#include "../../../includes/ui/series/SeriesPage.hpp"
#include "../../../includes/ui/common/SideBar.hpp"

#include <QPushButton>
#include <QGridLayout>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QScrollArea>
#include <QMessageBox>
#include <QFrame>
#include <QLayoutItem>
#include <QSizePolicy>

SeriesPage::SeriesPage(QSqlDatabase &database, QWidget *parent)
    : QWidget(parent)
{
    serieManager_ = new SerieManager(database);

    setupUI();
    refreshSeries();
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
        QPushButton:pressed {
            background-color: #616777;
            color: #FFFFFF;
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
    headerLayout->setSpacing(12);

    auto *titleBox = new QVBoxLayout();
    titleBox->setSpacing(5);

    auto *titleLabel = new QLabel("Series", contentWidget);
    titleLabel->setObjectName("pageTitle");

    titleBox->addWidget(titleLabel);

    scanSeriesButton_ = new QPushButton("Scan Series", contentWidget);
    scanSeriesButton_->setCursor(Qt::PointingHandCursor);
    scanSeriesButton_->setFixedSize(130, 38);

    connect(scanSeriesButton_, &QPushButton::clicked, this, &SeriesPage::scanSeries);

    headerLayout->addLayout(titleBox);
    headerLayout->addStretch(1);
    headerLayout->addWidget(scanSeriesButton_);

    mainLayout->addLayout(headerLayout);

    auto *sectionTitle = new QLabel("Your Library", contentWidget);
    sectionTitle->setObjectName("sectionTitle");

    mainLayout->addWidget(sectionTitle);

    seriesCountLabel_ = new QLabel("0 series", contentWidget);
    seriesCountLabel_->setObjectName("seriesCount");

    mainLayout->addWidget(seriesCountLabel_);

    seriesContainer_ = new QWidget(contentWidget);
    seriesContainer_->setStyleSheet("background-color: #1D202C;");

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

void SeriesPage::scanSeries()
{
    QString errorMessage;

    scanSeriesButton_->setEnabled(false);
    scanSeriesButton_->setText("Scanning...");

    if (!serieManager_->scanAllSources(&errorMessage)) {
        QMessageBox::warning(
            this,
            "Scan Failed",
            errorMessage
        );

        scanSeriesButton_->setEnabled(true);
        scanSeriesButton_->setText("Scan Series");

        refreshSeries();
        return;
    }

    refreshSeries();

    scanSeriesButton_->setEnabled(true);
    scanSeriesButton_->setText("Scan Series");

    QMessageBox::information(
        this,
        "Scan Completed",
        "Your series library has been successfully updated."
    );
}

void SeriesPage::refreshSeries()
{
    displaySeries();
}

void SeriesPage::displaySeries()
{
    while (QLayoutItem *item = seriesGrid_->takeAt(0)) {
        if (item->widget()) {
            item->widget()->deleteLater();
        }

        delete item;
    }

    QString errorMessage;

    const QList<Series> seriesList = serieManager_->getAllSeries(&errorMessage);

    if (!errorMessage.isEmpty()) {
        QMessageBox::warning(
            this,
            "Database Error",
            errorMessage
        );
        return;
    }

    seriesCountLabel_->setText(
        QString("%1 series").arg(seriesList.size())
    );

    if (seriesList.isEmpty()) {
        auto *emptyLabel = new QLabel(
            "Your series library is empty.\n"
            "Go to Settings to add your series folders.",
            seriesContainer_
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

        seriesGrid_->addWidget(emptyLabel, 0, 0, 1, 4);

        return;
    }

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
        iconLabel->setStyleSheet(R"(
            QLabel {
                font-size: 42px;
                background: transparent;
            }
        )");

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

        const QString seasonText = series.seasonCount > 1
            ? QString("%1 Seasons").arg(series.seasonCount)
            : QString("%1 Season").arg(series.seasonCount);

        const QString episodeText = series.episodeCount > 1
            ? QString("%1 Episodes").arg(series.episodeCount)
            : QString("%1 Episode").arg(series.episodeCount);

        auto *detailsLabel = new QLabel(
            seasonText + " · " + episodeText,
            card
        );

        detailsLabel->setAlignment(Qt::AlignCenter);
        detailsLabel->setStyleSheet(R"(
            QLabel {
                font-size: 11px;
                color: #757E93;
                background: transparent;
            }
        )");

        cardLayout->addStretch(1);
        cardLayout->addWidget(iconLabel);
        cardLayout->addWidget(nameLabel);
        cardLayout->addWidget(detailsLabel);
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
