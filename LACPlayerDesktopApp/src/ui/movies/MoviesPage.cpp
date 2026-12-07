#include "../../../includes/ui/movies/MoviesPage.hpp"

#include "../../../includes/ui/common/SideBar.hpp"
#include "../../../includes/core/MovieManager.hpp"
#include "../../../includes/ui/movies/SmbConnectionDialog.hpp"

#include <QPushButton>
#include <QGridLayout>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QScrollArea>
#include <QFileDialog>
#include <QMessageBox>
#include <QFrame>
#include <QLayoutItem>
#include <QCursor>
#include <QSizePolicy>


MoviesPage::MoviesPage(QSqlDatabase &database, QWidget *parent)
    : QWidget(parent)
{
    movieManager_ = new MovieManager(database);
    networkSourceManager_ = new NetworkSourceManager(this);

    setupUI();
    refreshMovies();
}


void MoviesPage::setupUI()
{
    auto *rootLayout = new QHBoxLayout(this);
    rootLayout->setContentsMargins(0, 0, 0, 0);
    rootLayout->setSpacing(0);

    sidebar_ = new Sidebar(this);

    connect(sidebar_, &Sidebar::navigationRequested, this, &MoviesPage::navigationRequested);
    connect(sidebar_, &Sidebar::profileRequested, this, &MoviesPage::profileRequested);
    connect(sidebar_, &Sidebar::logoutRequested, this, &MoviesPage::logoutRequested);

    sidebar_->setActiveSection("Movies");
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
    contentWidget->setObjectName("moviesContent");

    contentWidget->setStyleSheet(R"(
        QWidget#moviesContent {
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
        QLabel#movieCount {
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
        QFrame#movieCard {
            background-color: #2b2d42;
            border: 1px solid #353B4F;
            border-radius: 10px;
        }
        QFrame#movieCard:hover {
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

    auto *titleLabel = new QLabel("Movies", contentWidget);
    titleLabel->setObjectName("pageTitle");

    titleBox->addWidget(titleLabel);

    addMoviesButton_ = new QPushButton("Add Movies", contentWidget);
    addMoviesButton_->setCursor(Qt::PointingHandCursor);
    addMoviesButton_->setFixedSize(130, 38);

    connect(addMoviesButton_, &QPushButton::clicked, this, &MoviesPage::addMovieFolder);

    headerLayout->addLayout(titleBox);
    headerLayout->addStretch(1);
    headerLayout->addWidget(addMoviesButton_);

    addNetworkButton_ = new QPushButton("Add Network Folder", contentWidget);
    addNetworkButton_->setCursor(Qt::PointingHandCursor);
    addNetworkButton_->setFixedSize(170, 38);

    connect(addNetworkButton_, &QPushButton::clicked, this, &MoviesPage::addNetworkFolder);

    headerLayout->addWidget(addNetworkButton_);
    mainLayout->addLayout(headerLayout);

    auto *sectionTitle = new QLabel(
        "Your Library",
        contentWidget
    );

    sectionTitle->setObjectName("sectionTitle");
    mainLayout->addWidget(sectionTitle);

    movieCountLabel_ = new QLabel(
        "0 movies",
        contentWidget
    );

    movieCountLabel_->setObjectName("movieCount");
    mainLayout->addWidget(movieCountLabel_);

    movieContainer_ = new QWidget(contentWidget);

    movieContainer_->setStyleSheet(
        "background-color: #1D202C;"
    );

    movieContainer_->setSizePolicy(
        QSizePolicy::Preferred,
        QSizePolicy::Minimum
    );

    movieGrid_ = new QGridLayout(movieContainer_);

    movieGrid_->setContentsMargins(0, 5, 0, 5);
    movieGrid_->setAlignment(Qt::AlignTop | Qt::AlignLeft);
    movieGrid_->setHorizontalSpacing(18);
    movieGrid_->setVerticalSpacing(22);

    mainLayout->addWidget(movieContainer_);
    mainLayout->addStretch(1);

    pageScrollArea->setWidget(contentWidget);

    rootLayout->addWidget(pageScrollArea, 1);
}


void MoviesPage::addMovieFolder()
{
    const QString folderPath = QFileDialog::getExistingDirectory(
        this,
        "Select a folder containing movies",
        QString(),
        QFileDialog::ShowDirsOnly
    );

    if (folderPath.isEmpty()) {
        return;
    }

    QString errorMessage;

    if (!movieManager_->addMovieSource(folderPath, &errorMessage)) {
        QMessageBox::warning(this, "Scan error", errorMessage);
        return;
    }

    refreshMovies();

    QMessageBox::information(
        this,
        "Scan completed",
        "The selected folder has been scanned successfully."
    );
}

void MoviesPage::addNetworkFolder()
{
    SmbConnectionDialog dialog(this);

    if (dialog.exec() != QDialog::Accepted) {
        return;
    }

    const QString server = dialog.serverAddress();
    const QString share = dialog.shareName();
    const QString username = dialog.username();
    QString mountPath;
    QString errorMessage;

    const bool connectionSuccessful =
        networkSourceManager_->connectSMB(
            server,
            share,
            username,
            &mountPath,
            &errorMessage
        );

    if (!connectionSuccessful) {
        QMessageBox::warning(
            this,
            "SMB Connection Failed",
            errorMessage
        );
        return;
    }

    const bool scanSuccessful = movieManager_->addMovieSource(mountPath, &errorMessage);

    if (!scanSuccessful) {
        QMessageBox::warning(
            this,
            "Network Scan Failed",
            errorMessage
        );
        return;
    }

    refreshMovies();

    QMessageBox::information(
        this,
        "Connection Successful",
        "The SMB share has been connected and scanned successfully."
    );
}

void MoviesPage::refreshMovies()
{
    displayMovies();
}


void MoviesPage::displayMovies()
{
    while (QLayoutItem *item = movieGrid_->takeAt(0)) {
        if (item->widget()) {
            item->widget()->deleteLater();
        }

        delete item;
    }

    QString errorMessage;

    const QList<Movie> movies =
        movieManager_->getAllMovies(&errorMessage);

    if (!errorMessage.isEmpty()) {
        QMessageBox::warning(
            this,
            "Database error",
            errorMessage
        );
        return;
    }

    movieCountLabel_->setText(
        QString("%1 movies").arg(movies.size())
    );

    if (movies.isEmpty()) {
        auto *emptyLabel = new QLabel(
            "Your movie library is empty.\n"
            "Add a local folder or a network folder to get started.",
            movieContainer_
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

        movieGrid_->addWidget(emptyLabel, 0, 0, 1, 4);

        return;
    }

    const int columns = 4;

    for (int i = 0; i < movies.size(); ++i) {
        const Movie &movie = movies.at(i);

        auto *card = new QFrame(movieContainer_);
        card->setObjectName("movieCard");
        card->setFixedSize(190, 150);

        auto *cardLayout = new QVBoxLayout(card);

        cardLayout->setContentsMargins(12, 12, 12, 12);
        cardLayout->setSpacing(8);

        auto *iconLabel = new QLabel("🎬", card);
        iconLabel->setAlignment(Qt::AlignCenter);

        iconLabel->setStyleSheet(R"(
            QLabel {
                font-size: 42px;
                background: transparent;
            }
        )");

        auto *nameLabel = new QLabel(movie.title, card);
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

        auto *extensionLabel = new QLabel(
            movie.fileExtension.toUpper(),
            card
        );

        extensionLabel->setAlignment(Qt::AlignCenter);
        extensionLabel->setStyleSheet(R"(
            QLabel {
                font-size: 11px;
                color: #757E93;
                background: transparent;
            }
        )");

        cardLayout->addStretch(1);
        cardLayout->addWidget(iconLabel);
        cardLayout->addWidget(nameLabel);
        cardLayout->addWidget(extensionLabel);
        cardLayout->addStretch(1);

        const int row = i / columns;
        const int column = i % columns;

        movieGrid_->addWidget(card, row, column);
    }
}

void MoviesPage::setActiveSection(const QString &section)
{
    if (sidebar_) {
        sidebar_->setActiveSection(section);
    }
}
