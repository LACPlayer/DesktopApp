#include "../../../includes/ui/settings/SettingsPage.hpp"
#include "../../../includes/ui/common/SideBar.hpp"
#include "../../../includes/core/MovieManager.hpp"
#include "../../../includes/core/NetworkSourceManager.hpp"
#include "../../../includes/ui/movies/SmbConnectionDialog.hpp"

#include <QPushButton>
#include <QToolButton>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QScrollArea>
#include <QFileDialog>
#include <QMessageBox>
#include <QFrame>
#include <QSqlQuery>
#include <QSqlError>
#include <QVariant>
#include <QCursor>
#include <QDir>
#include <QSizePolicy>
#include <QFileInfo>
#include <QDialog>
#include <QIcon>

SettingsPage::SettingsPage(QSqlDatabase &database, QWidget *parent)
    : QWidget(parent), database_(database)
{
    movieManager_ = new MovieManager(database_);
    networkSourceManager_ = new NetworkSourceManager(this);
    setupUI();
    refreshSources();
}

QWidget *SettingsPage::createAccordionSection(const QString &title, QWidget *content, bool expanded)
{
    auto *section = new QFrame();
    section->setObjectName("accordionSection");

    auto *sectionLayout = new QVBoxLayout(section);
    sectionLayout->setContentsMargins(0, 0, 0, 0);
    sectionLayout->setSpacing(0);

    auto *headerButton = new QToolButton(section);
    headerButton->setText(title);
    headerButton->setCheckable(true);
    headerButton->setChecked(expanded);
    headerButton->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
    headerButton->setArrowType(expanded ? Qt::DownArrow : Qt::RightArrow);
    headerButton->setCursor(Qt::PointingHandCursor);
    headerButton->setMinimumHeight(52);
    headerButton->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    headerButton->setStyleSheet(R"(
        QToolButton {
            background-color: #30364A;
            color: #FFFFFF;
            border: 1px solid #454D65;
            border-radius: 10px;
            padding: 14px 18px;
            text-align: left;
            font-size: 15px;
            font-weight: 700;
        }
        QToolButton:hover {
            background-color: #3D4660;
            border: 1px solid #757E93;
        }
        QToolButton:checked {
            border-bottom-left-radius: 0px;
            border-bottom-right-radius: 0px;
        }
    )");

    auto *contentContainer = new QWidget(section);
    auto *contentLayout = new QVBoxLayout(contentContainer);
    contentLayout->setContentsMargins(20, 16, 20, 20);
    contentLayout->setSpacing(12);
    contentLayout->addWidget(content);

    contentContainer->setStyleSheet(R"(
        QWidget {
            background-color: #2B2D42;
            border-bottom-left-radius: 10px;
            border-bottom-right-radius: 10px;
        }
    )");

    contentContainer->setVisible(expanded);

    connect(headerButton, &QToolButton::toggled, this, [headerButton, contentContainer](bool checked) {
        contentContainer->setVisible(checked);
        headerButton->setArrowType(checked ? Qt::DownArrow : Qt::RightArrow);
    });

    sectionLayout->addWidget(headerButton);
    sectionLayout->addWidget(contentContainer);

    return section;
}

void SettingsPage::setupUI()
{
    auto *rootLayout = new QHBoxLayout(this);
    rootLayout->setContentsMargins(0, 0, 0, 0);
    rootLayout->setSpacing(0);

    sidebar_ = new Sidebar(this);

    connect(sidebar_, &Sidebar::navigationRequested, this, &SettingsPage::navigationRequested);
    connect(sidebar_, &Sidebar::profileRequested, this, &SettingsPage::profileRequested);
    connect(sidebar_, &Sidebar::logoutRequested, this, &SettingsPage::logoutRequested);

    sidebar_->setActiveSection("Settings");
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
            background: #454D65;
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
    contentWidget->setObjectName("settingsContent");
    contentWidget->setStyleSheet(R"(
        QWidget#settingsContent {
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
            color: #9BA3B8;
            background: transparent;
        }
        QLabel#sectionTitle {
            font-size: 18px;
            font-weight: 600;
            color: #FFFFFF;
            background: transparent;
        }
        QLabel#sourceCount {
            font-size: 12px;
            color: #9BA3B8;
            background: transparent;
        }
        QPushButton#addSourceButton {
            background-color: #454D65;
            color: #FFFFFF;
            border: 1px solid #68738F;
            border-radius: 8px;
            padding: 10px 18px;
            font-size: 13px;
            font-weight: 700;
        }
        QPushButton#addSourceButton:hover {
            background-color: #596581;
            border: 1px solid #9BA3B8;
        }
        QPushButton#addSourceButton:pressed {
            background-color: #353B4F;
        }
        QPushButton#removeButton {
            background-color: #472C38;
            color: #F08080;
            border: 1px solid #8B3A46;
            border-radius: 8px;
        }
        QPushButton#removeButton:hover {
            background-color: #713A49;
            border: 1px solid #F08080;
        }
        QFrame#sourceCard {
            background-color: #34384F;
            border: 1px solid #454D65;
            border-radius: 10px;
        }
        QLabel#sourceName {
            color: #FFFFFF;
            font-size: 14px;
            font-weight: 700;
            background: transparent;
        }
        QLabel#sourcePath {
            color: #9BA3B8;
            font-size: 11px;
            background: transparent;
        }
    )");

    auto *mainLayout = new QVBoxLayout(contentWidget);
    mainLayout->setContentsMargins(36, 32, 36, 36);
    mainLayout->setSpacing(20);

    auto *headerLayout = new QHBoxLayout();
    auto *titleBox = new QVBoxLayout();
    titleBox->setSpacing(5);

    auto *titleLabel = new QLabel("Settings", contentWidget);
    titleLabel->setObjectName("pageTitle");

    auto *subtitleLabel = new QLabel("Manage your LACPlayer configuration.", contentWidget);
    subtitleLabel->setObjectName("pageSubtitle");

    titleBox->addWidget(titleLabel);
    titleBox->addWidget(subtitleLabel);
    headerLayout->addLayout(titleBox);
    headerLayout->addStretch(1);
    mainLayout->addLayout(headerLayout);

    auto *mediaSourcesContent = new QWidget();
    auto *mediaLayout = new QVBoxLayout(mediaSourcesContent);
    mediaLayout->setContentsMargins(0, 0, 0, 0);
    mediaLayout->setSpacing(16);

    auto *descriptionLabel = new QLabel("Manage the folders used by LACPlayer to find your movies.", mediaSourcesContent);
    descriptionLabel->setObjectName("pageSubtitle");
    mediaLayout->addWidget(descriptionLabel);

    auto *buttonsLayout = new QHBoxLayout();
    buttonsLayout->setSpacing(12);

    addLocalButton_ = new QPushButton("Add Local Folder", mediaSourcesContent);
    addLocalButton_->setObjectName("addSourceButton");
    addLocalButton_->setCursor(Qt::PointingHandCursor);
    addLocalButton_->setFixedHeight(42);
    connect(addLocalButton_, &QPushButton::clicked, this, &SettingsPage::addLocalFolder);

    addNetworkButton_ = new QPushButton("Add Network Folder", mediaSourcesContent);
    addNetworkButton_->setObjectName("addSourceButton");
    addNetworkButton_->setCursor(Qt::PointingHandCursor);
    addNetworkButton_->setFixedHeight(42);
    connect(addNetworkButton_, &QPushButton::clicked, this, &SettingsPage::addNetworkFolder);

    buttonsLayout->addWidget(addLocalButton_);
    buttonsLayout->addWidget(addNetworkButton_);
    buttonsLayout->addStretch(1);
    mediaLayout->addLayout(buttonsLayout);

    auto *sourcesTitleLayout = new QHBoxLayout();
    auto *sourcesTitle = new QLabel("Registered Sources", mediaSourcesContent);
    sourcesTitle->setObjectName("sectionTitle");

    sourceCountLabel_ = new QLabel("0 sources", mediaSourcesContent);
    sourceCountLabel_->setObjectName("sourceCount");

    sourcesTitleLayout->addWidget(sourcesTitle);
    sourcesTitleLayout->addStretch(1);
    sourcesTitleLayout->addWidget(sourceCountLabel_);
    mediaLayout->addLayout(sourcesTitleLayout);

    sourcesContainer_ = new QWidget(mediaSourcesContent);
    sourcesContainer_->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Minimum);
    sourcesLayout_ = new QVBoxLayout(sourcesContainer_);
    sourcesLayout_->setContentsMargins(0, 0, 0, 0);
    sourcesLayout_->setSpacing(12);
    mediaLayout->addWidget(sourcesContainer_);

    auto *appearanceContent = new QWidget();
    auto *appearanceLayout = new QVBoxLayout(appearanceContent);
    appearanceLayout->setContentsMargins(0, 0, 0, 0);

    auto *appearanceLabel = new QLabel("Appearance customization options will be available here.", appearanceContent);
    appearanceLabel->setWordWrap(true);
    appearanceLabel->setStyleSheet("color: #9BA3B8; font-size: 13px; background: transparent;");
    appearanceLayout->addWidget(appearanceLabel);

    mainLayout->addWidget(createAccordionSection("Media Sources", mediaSourcesContent, false));
    mainLayout->addWidget(createAccordionSection("Appearance", appearanceContent, false));
    mainLayout->addStretch(1);

    pageScrollArea->setWidget(contentWidget);
    rootLayout->addWidget(pageScrollArea, 1);
}

void SettingsPage::addLocalFolder()
{
    const QString folderPath = QFileDialog::getExistingDirectory(
        this, "Select a folder containing movies", QDir::homePath(), QFileDialog::ShowDirsOnly
    );

    if (folderPath.isEmpty())
        return;

    QString errorMessage;

    if (!movieManager_->addMovieSource(folderPath, &errorMessage)) {
        QMessageBox::warning(this, "Folder Registration Failed", errorMessage);
        return;
    }

    refreshSources();
    QMessageBox::information(this, "Folder Added", "The local folder has been registered and scanned successfully.");
}

void SettingsPage::addNetworkFolder()
{
    SmbConnectionDialog dialog(this);

    if (dialog.exec() != QDialog::Accepted)
        return;

    QString mountPath;
    QString errorMessage;

    if (!networkSourceManager_->connectSMB(
            dialog.serverAddress(), dialog.shareName(), dialog.username(), &mountPath, &errorMessage)) {
        QMessageBox::warning(this, "SMB Connection Failed", errorMessage);
        return;
    }

    if (!movieManager_->addMovieSource(mountPath, &errorMessage)) {
        QMessageBox::warning(this, "Network Folder Registration Failed", errorMessage);
        return;
    }

    refreshSources();
    QMessageBox::information(this, "Network Folder Added", "The network folder has been connected and scanned successfully.");
}

void SettingsPage::refreshSources()
{
    displaySources();
}

void SettingsPage::displaySources()
{
    while (QLayoutItem *item = sourcesLayout_->takeAt(0)) {
        if (item->widget())
            item->widget()->deleteLater();

        delete item;
    }

    QSqlQuery query(database_);
    query.prepare("SELECT id, folder_path FROM movie_sources ORDER BY id");

    if (!query.exec()) {
        QMessageBox::warning(this, "Database Error", query.lastError().text());
        return;
    }

    int sourceCount = 0;

    while (query.next()) {
        ++sourceCount;

        const int sourceId = query.value("id").toInt();
        const QString folderPath = query.value("folder_path").toString();

        auto *card = new QFrame(sourcesContainer_);
        card->setObjectName("sourceCard");

        auto *cardLayout = new QHBoxLayout(card);
        cardLayout->setContentsMargins(18, 14, 18, 14);
        cardLayout->setSpacing(16);

        auto *infoLayout = new QVBoxLayout();
        infoLayout->setSpacing(5);

        auto *sourceName = new QLabel(QFileInfo(folderPath).fileName(), card);
        if (sourceName->text().isEmpty())
            sourceName->setText(folderPath);
        sourceName->setObjectName("sourceName");

        auto *sourcePath = new QLabel(folderPath, card);
        sourcePath->setObjectName("sourcePath");
        sourcePath->setWordWrap(true);

        infoLayout->addWidget(sourceName);
        infoLayout->addWidget(sourcePath);

        auto *removeButton = new QPushButton(card);
        removeButton->setObjectName("removeButton");
        removeButton->setIcon(QIcon("assets/icons/lightTrash.png"));
        removeButton->setIconSize(QSize(20, 20));
        removeButton->setCursor(Qt::PointingHandCursor);
        removeButton->setFixedSize(40, 40);
        removeButton->setToolTip("Remove source");

        connect(removeButton, &QPushButton::clicked, this, [this, sourceId, folderPath]() {
            removeSource(sourceId, folderPath);
        });

        cardLayout->addLayout(infoLayout, 1);
        cardLayout->addWidget(removeButton);
        sourcesLayout_->addWidget(card);
    }

    query.finish();
    sourceCountLabel_->setText(QString("%1 sources").arg(sourceCount));

    if (sourceCount == 0) {
        auto *emptyLabel = new QLabel(
            "No media sources registered yet.\nAdd a local or network folder to get started.",
            sourcesContainer_
        );

        emptyLabel->setAlignment(Qt::AlignCenter);
        emptyLabel->setMinimumHeight(140);
        emptyLabel->setStyleSheet(R"(
            QLabel {
                color: #9BA3B8;
                font-size: 13px;
                background: transparent;
            }
        )");

        sourcesLayout_->addWidget(emptyLabel);
    }
}

void SettingsPage::removeSource(int sourceId, const QString &folderPath)
{
    const auto confirmation = QMessageBox::question(
        this,
        "Remove Media Source",
        QString("Are you sure you want to remove this source?\n\n%1\n\nIts indexed movies will also be removed from the library.").arg(folderPath),
        QMessageBox::Yes | QMessageBox::No,
        QMessageBox::No
    );

    if (confirmation != QMessageBox::Yes)
        return;

    if (!database_.transaction()) {
        QMessageBox::warning(this, "Database Error", database_.lastError().text());
        return;
    }

    QSqlQuery moviesQuery(database_);
    moviesQuery.prepare("DELETE FROM movies WHERE source_id = :sourceId");
    moviesQuery.bindValue(":sourceId", sourceId);

    if (!moviesQuery.exec()) {
        database_.rollback();
        QMessageBox::warning(this, "Removal Failed", moviesQuery.lastError().text());
        return;
    }

    QSqlQuery sourceQuery(database_);
    sourceQuery.prepare("DELETE FROM movie_sources WHERE id = :sourceId");
    sourceQuery.bindValue(":sourceId", sourceId);

    if (!sourceQuery.exec()) {
        database_.rollback();
        QMessageBox::warning(this, "Removal Failed", sourceQuery.lastError().text());
        return;
    }

    if (!database_.commit()) {
        database_.rollback();
        QMessageBox::warning(this, "Database Error", database_.lastError().text());
        return;
    }

    refreshSources();
    QMessageBox::information(this, "Source Removed", "The media source has been removed from your library.");
}

void SettingsPage::setActiveSection(const QString &section)
{
    if (sidebar_)
        sidebar_->setActiveSection(section);
}
