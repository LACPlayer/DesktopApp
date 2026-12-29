// #include "../../../includes/ui/settings/SettingsPage.hpp"

// #include "../../../includes/core/MovieManager.hpp"
// #include "../../../includes/core/music/MusicManager.hpp"
// #include "../../../includes/core/NetworkSourceManager.hpp"
// #include "../../../includes/core/SerieManager.hpp"
// #include "../../../includes/ui/common/SideBar.hpp"
// #include "../../../includes/ui/movies/SmbConnectionDialog.hpp"

// #include <QCursor>
// #include <QDialog>
// #include <QDir>
// #include <QFileDialog>
// #include <QFileInfo>
// #include <QFrame>
// #include <QHBoxLayout>
// #include <QIcon>
// #include <QLabel>
// #include <QLayoutItem>
// #include <QMessageBox>
// #include <QPushButton>
// #include <QScrollArea>
// #include <QSize>
// #include <QSizePolicy>
// #include <QSqlError>
// #include <QSqlQuery>
// #include <QToolButton>
// #include <QVBoxLayout>
// #include <QVariant>

// SettingsPage::SettingsPage(
//     QSqlDatabase& database, QWidget* parent
// )
//     : QWidget(parent)
//     , database_(database)
// {
//     movieManager_ = new MovieManager(database_);
//     serieManager_ = new SerieManager(database_);
//     musicManager_ = new MusicManager(database_);
//     networkSourceManager_ = new NetworkSourceManager(this);

//     setupUI();
//     refreshSources();
// }

// QWidget* SettingsPage::createAccordionSection(
//     const QString& title, QWidget* content, bool expanded
// )
// {
//     auto* section = new QFrame();
//     section->setObjectName("accordionSection");

//     auto* sectionLayout = new QVBoxLayout(section);
//     sectionLayout->setContentsMargins(0, 0, 0, 0);
//     sectionLayout->setSpacing(0);

//     auto* headerButton = new QToolButton(section);
//     headerButton->setText(title);
//     headerButton->setCheckable(true);
//     headerButton->setChecked(expanded);
//     headerButton->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
//     headerButton->setArrowType(expanded ? Qt::DownArrow : Qt::RightArrow);
//     headerButton->setCursor(Qt::PointingHandCursor);
//     headerButton->setMinimumHeight(52);
//     headerButton->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
//     headerButton->setStyleSheet(R"(
//         QToolButton {
//             background-color: #30364A;
//             color: #FFFFFF;
//             border: 1px solid #454D65;
//             border-radius: 10px;
//             padding: 14px 18px;
//             text-align: left;
//             font-size: 15px;
//             font-weight: 700;
//         }
//         QToolButton:hover {
//             background-color: #3D4660;
//             border: 1px solid #757E93;
//         }
//         QToolButton:checked {
//             border-bottom-left-radius: 0px;
//             border-bottom-right-radius: 0px;
//         }
//     )");

//     auto* contentContainer = new QWidget(section);
//     auto* contentLayout = new QVBoxLayout(contentContainer);
//     contentLayout->setContentsMargins(20, 16, 20, 20);
//     contentLayout->setSpacing(12);
//     contentLayout->addWidget(content);

//     contentContainer->setStyleSheet(R"(
//         QWidget {
//             background-color: #2B2D42;
//             border-bottom-left-radius: 10px;
//             border-bottom-right-radius: 10px;
//         }
//     )");

//     contentContainer->setVisible(expanded);

//     connect(
//         headerButton, &QToolButton::toggled, this, [headerButton, contentContainer](bool checked) {
//             contentContainer->setVisible(checked);
//             headerButton->setArrowType(checked ? Qt::DownArrow : Qt::RightArrow);
//         }
//     );

//     sectionLayout->addWidget(headerButton);
//     sectionLayout->addWidget(contentContainer);

//     return section;
// }

// QWidget* SettingsPage::createSourceGroup(
//     const QString& title,
//     const QString& description,
//     QPushButton*& addLocalButton,
//     QPushButton*& addNetworkButton,
//     QLabel*& sourceCountLabel,
//     QWidget*& sourcesContainer,
//     QVBoxLayout*& sourcesLayout,
//     const std::function<void()>& addLocalAction,
//     const std::function<void()>& addNetworkAction
// )
// {
//     auto* group = new QWidget();
//     auto* groupLayout = new QVBoxLayout(group);
//     groupLayout->setContentsMargins(0, 0, 0, 0);
//     groupLayout->setSpacing(12);

//     auto* titleLabel = new QLabel(title, group);
//     titleLabel->setObjectName("sectionTitle");
//     groupLayout->addWidget(titleLabel);

//     auto* descriptionLabel = new QLabel(description, group);
//     descriptionLabel->setObjectName("pageSubtitle");
//     descriptionLabel->setWordWrap(true);
//     groupLayout->addWidget(descriptionLabel);

//     auto* buttonsLayout = new QHBoxLayout();
//     buttonsLayout->setSpacing(12);

//     addLocalButton = new QPushButton("Add Local Folder", group);
//     addLocalButton->setObjectName("addSourceButton");
//     addLocalButton->setCursor(Qt::PointingHandCursor);
//     addLocalButton->setFixedHeight(42);

//     addNetworkButton = new QPushButton("Add Network Folder", group);
//     addNetworkButton->setObjectName("addSourceButton");
//     addNetworkButton->setCursor(Qt::PointingHandCursor);
//     addNetworkButton->setFixedHeight(42);

//     connect(addLocalButton, &QPushButton::clicked, this, addLocalAction);
//     connect(addNetworkButton, &QPushButton::clicked, this, addNetworkAction);

//     buttonsLayout->addWidget(addLocalButton);
//     buttonsLayout->addWidget(addNetworkButton);
//     buttonsLayout->addStretch(1);
//     groupLayout->addLayout(buttonsLayout);

//     auto* sourcesTitleLayout = new QHBoxLayout();
//     auto* sourcesTitle = new QLabel("Registered Sources", group);
//     sourcesTitle->setObjectName("sectionTitle");

//     sourceCountLabel = new QLabel("0 sources", group);
//     sourceCountLabel->setObjectName("sourceCount");

//     sourcesTitleLayout->addWidget(sourcesTitle);
//     sourcesTitleLayout->addStretch(1);
//     sourcesTitleLayout->addWidget(sourceCountLabel);
//     groupLayout->addLayout(sourcesTitleLayout);

//     sourcesContainer = new QWidget(group);
//     sourcesContainer->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Minimum);

//     sourcesLayout = new QVBoxLayout(sourcesContainer);
//     sourcesLayout->setContentsMargins(0, 0, 0, 0);
//     sourcesLayout->setSpacing(12);

//     groupLayout->addWidget(sourcesContainer);

//     return group;
// }

// void SettingsPage::setupUI()
// {
//     auto* rootLayout = new QHBoxLayout(this);
//     rootLayout->setContentsMargins(0, 0, 0, 0);
//     rootLayout->setSpacing(0);

//     sidebar_ = new Sidebar(this);

//     connect(sidebar_, &Sidebar::navigationRequested, this, &SettingsPage::navigationRequested);
//     connect(sidebar_, &Sidebar::profileRequested, this, &SettingsPage::profileRequested);
//     connect(sidebar_, &Sidebar::logoutRequested, this, &SettingsPage::logoutRequested);

//     sidebar_->setActiveSection("Settings");
//     rootLayout->addWidget(sidebar_);

//     auto* pageScrollArea = new QScrollArea(this);
//     pageScrollArea->setWidgetResizable(true);
//     pageScrollArea->setFrameShape(QFrame::NoFrame);
//     pageScrollArea->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
//     pageScrollArea->setStyleSheet(R"(
//         QScrollArea {
//             background-color: #1D202C;
//             border: none;
//         }
//         QScrollBar:vertical {
//             background: #1D202C;
//             width: 8px;
//             margin: 0px;
//         }
//         QScrollBar::handle:vertical {
//             background: #454D65;
//             border-radius: 4px;
//             min-height: 24px;
//         }
//         QScrollBar::handle:vertical:hover {
//             background: #757E93;
//         }
//         QScrollBar::add-line:vertical,
//         QScrollBar::sub-line:vertical {
//             height: 0px;
//         }
//     )");

//     auto* contentWidget = new QWidget();
//     contentWidget->setObjectName("settingsContent");
//     contentWidget->setStyleSheet(R"(
//         QWidget#settingsContent {
//             background-color: #1D202C;
//             color: #C7C9D3;
//             font-family: Arial;
//         }
//         QLabel#pageTitle {
//             font-size: 28px;
//             font-weight: 700;
//             color: #FFFFFF;
//             background: transparent;
//         }
//         QLabel#pageSubtitle {
//             font-size: 13px;
//             color: #9BA3B8;
//             background: transparent;
//         }
//         QLabel#sectionTitle {
//             font-size: 18px;
//             font-weight: 600;
//             color: #FFFFFF;
//             background: transparent;
//         }
//         QLabel#sourceCount {
//             font-size: 12px;
//             color: #9BA3B8;
//             background: transparent;
//         }
//         QPushButton#addSourceButton {
//             background-color: #454D65;
//             color: #FFFFFF;
//             border: 1px solid #68738F;
//             border-radius: 8px;
//             padding: 10px 18px;
//             font-size: 13px;
//             font-weight: 700;
//         }
//         QPushButton#addSourceButton:hover {
//             background-color: #596581;
//             border: 1px solid #9BA3B8;
//         }
//         QPushButton#addSourceButton:pressed {
//             background-color: #353B4F;
//         }
//         QPushButton#removeButton {
//             background-color: #472C38;
//             color: #F08080;
//             border: 1px solid #8B3A46;
//             border-radius: 8px;
//         }
//         QPushButton#removeButton:hover {
//             background-color: #713A49;
//             border: 1px solid #F08080;
//         }
//         QFrame#sourceCard {
//             background-color: #34384F;
//             border: 1px solid #454D65;
//             border-radius: 10px;
//         }
//         QLabel#sourceName {
//             color: #FFFFFF;
//             font-size: 14px;
//             font-weight: 700;
//             background: transparent;
//         }
//         QLabel#sourcePath {
//             color: #9BA3B8;
//             font-size: 11px;
//             background: transparent;
//         }
//     )");

//     auto* mainLayout = new QVBoxLayout(contentWidget);
//     mainLayout->setContentsMargins(36, 32, 36, 36);
//     mainLayout->setSpacing(20);

//     auto* headerLayout = new QHBoxLayout();
//     auto* titleBox = new QVBoxLayout();
//     titleBox->setSpacing(5);

//     auto* titleLabel = new QLabel("Settings", contentWidget);
//     titleLabel->setObjectName("pageTitle");

//     auto* subtitleLabel = new QLabel("Manage your LACPlayer configuration.", contentWidget);
//     subtitleLabel->setObjectName("pageSubtitle");

//     titleBox->addWidget(titleLabel);
//     titleBox->addWidget(subtitleLabel);
//     headerLayout->addLayout(titleBox);
//     headerLayout->addStretch(1);
//     mainLayout->addLayout(headerLayout);

//     auto* mediaSourcesContent = new QWidget();
//     auto* mediaLayout = new QVBoxLayout(mediaSourcesContent);
//     mediaLayout->setContentsMargins(0, 0, 0, 0);
//     mediaLayout->setSpacing(24);

//     auto* movieGroup = createSourceGroup(
//         "Movie Sources",
//         "Manage the folders used by LACPlayer to find your movies.",
//         addMovieLocalButton_,
//         addMovieNetworkButton_,
//         movieSourceCountLabel_,
//         movieSourcesContainer_,
//         movieSourcesLayout_,
//         [this]() { addLocalFolder("movie"); },
//         [this]() { addNetworkFolder("movie"); }
//     );

//     auto* seriesGroup = createSourceGroup(
//         "Series Sources",
//         "Manage the folders used by LACPlayer to find your series and episodes.",
//         addSeriesLocalButton_,
//         addSeriesNetworkButton_,
//         seriesSourceCountLabel_,
//         seriesSourcesContainer_,
//         seriesSourcesLayout_,
//         [this]() { addLocalFolder("series"); },
//         [this]() { addNetworkFolder("series"); }
//     );

//     auto* musicGroup = createSourceGroup(
//         "Music Sources",
//         "Manage the folders used by LACPlayer to find your music tracks.",
//         addMusicLocalButton_,
//         addMusicNetworkButton_,
//         musicSourceCountLabel_,
//         musicSourcesContainer_,
//         musicSourcesLayout_,
//         [this]() { addLocalFolder("music"); },
//         [this]() { addNetworkFolder("music"); }
//     );

//     mediaLayout->addWidget(movieGroup);
//     mediaLayout->addWidget(seriesGroup);
//     mediaLayout->addWidget(musicGroup);

//     auto* appearanceContent = new QWidget();
//     auto* appearanceLayout = new QVBoxLayout(appearanceContent);
//     appearanceLayout->setContentsMargins(0, 0, 0, 0);

//     auto* appearanceLabel =
//         new QLabel("Appearance customization options will be available here.", appearanceContent);
//     appearanceLabel->setWordWrap(true);
//     appearanceLabel->setStyleSheet("color: #9BA3B8; font-size: 13px; background: transparent;");
//     appearanceLayout->addWidget(appearanceLabel);

//     mainLayout->addWidget(createAccordionSection("Media Sources", mediaSourcesContent, false));
//     mainLayout->addWidget(createAccordionSection("Appearance", appearanceContent, false));
//     mainLayout->addStretch(1);

//     pageScrollArea->setWidget(contentWidget);
//     rootLayout->addWidget(pageScrollArea, 1);
// }

// void SettingsPage::addLocalFolder(
//     const QString& sourceType
// )
// {
//     QString folderTitle;

//     if (sourceType == "series")
//     {
//         folderTitle = "Select a folder containing series";
//     }
//     else if (sourceType == "music")
//     {
//         folderTitle = "Select a folder containing music";
//     }
//     else
//     {
//         folderTitle = "Select a folder containing movies";
//     }

//     const QString folderPath = QFileDialog::getExistingDirectory(
//         this, folderTitle, QDir::homePath(), QFileDialog::ShowDirsOnly
//     );

//     if (folderPath.isEmpty())
//         return;

//     QString errorMessage;
//     bool success = false;

//     if (sourceType == "series")
//     {
//         success = serieManager_->addSeriesSource(folderPath, &errorMessage);
//     }
//     else if (sourceType == "music")
//     {
//         success = musicManager_->addMusicSource(folderPath, &errorMessage);
//     }
//     else
//     {
//         success = movieManager_->addMovieSource(folderPath, &errorMessage);
//     }

//     if (!success)
//     {
//         QMessageBox::warning(this, "Folder Registration Failed", errorMessage);
//         return;
//     }

//     refreshSources();

//     QString mediaName = sourceType == "series"  ? "series"
//                         : sourceType == "music" ? "music"
//                                                 : "movies";

//     QMessageBox::information(
//         this,
//         "Folder Added",
//         "The local folder has been registered and scanned for " + mediaName + "."
//     );
// }

// void SettingsPage::addNetworkFolder(
//     const QString& sourceType
// )
// {
//     SmbConnectionDialog dialog(this);

//     if (dialog.exec() != QDialog::Accepted)
//         return;

//     QString mountPath;
//     QString errorMessage;

//     if (!networkSourceManager_->connectSMB(
//             dialog.serverAddress(), dialog.shareName(), dialog.username(), &mountPath, &errorMessage
//         ))
//     {
//         QMessageBox::warning(this, "SMB Connection Failed", errorMessage);
//         return;
//     }

//     bool success = false;

//     if (sourceType == "series")
//     {
//         success = serieManager_->addSeriesSource(mountPath, &errorMessage);
//     }
//     else if (sourceType == "music")
//     {
//         success = musicManager_->addMusicSource(mountPath, &errorMessage);
//     }
//     else
//     {
//         success = movieManager_->addMovieSource(mountPath, &errorMessage);
//     }

//     if (!success)
//     {
//         QMessageBox::warning(this, "Network Folder Registration Failed", errorMessage);
//         return;
//     }

//     refreshSources();

//     QString mediaName = sourceType == "series"  ? "series"
//                         : sourceType == "music" ? "music"
//                                                 : "movies";

//     QMessageBox::information(
//         this,
//         "Network Folder Added",
//         "The network folder has been connected and scanned for " + mediaName + "."
//     );
// }

// void SettingsPage::refreshSources()
// {
//     displaySources();
// }

// void SettingsPage::displaySources()
// {
//     displaySourceList(
//         "movie_sources",
//         "movie",
//         movieSourcesContainer_,
//         movieSourcesLayout_,
//         movieSourceCountLabel_
//     );

//     displaySourceList(
//         "series_sources",
//         "series",
//         seriesSourcesContainer_,
//         seriesSourcesLayout_,
//         seriesSourceCountLabel_
//     );

//     displaySourceList(
//         "music_sources",
//         "music",
//         musicSourcesContainer_,
//         musicSourcesLayout_,
//         musicSourceCountLabel_
//     );
// }

// void SettingsPage::displaySourceList(
//     const QString& tableName,
//     const QString& sourceType,
//     QWidget* sourcesContainer,
//     QVBoxLayout* sourcesLayout,
//     QLabel* sourceCountLabel
// )
// {
//     while (QLayoutItem* item = sourcesLayout->takeAt(0))
//     {
//         if (item->widget())
//             item->widget()->deleteLater();

//         delete item;
//     }

//     QSqlQuery query(database_);
//     query.prepare(QString("SELECT id, folder_path FROM %1 ORDER BY id").arg(tableName));

//     if (!query.exec())
//     {
//         QMessageBox::warning(this, "Database Error", query.lastError().text());
//         return;
//     }

//     int sourceCount = 0;

//     while (query.next())
//     {
//         ++sourceCount;

//         const int sourceId = query.value("id").toInt();
//         const QString folderPath = query.value("folder_path").toString();

//         auto* card = new QFrame(sourcesContainer);
//         card->setObjectName("sourceCard");

//         auto* cardLayout = new QHBoxLayout(card);
//         cardLayout->setContentsMargins(18, 14, 18, 14);
//         cardLayout->setSpacing(16);

//         auto* infoLayout = new QVBoxLayout();
//         infoLayout->setSpacing(5);

//         auto* sourceName = new QLabel(QFileInfo(folderPath).fileName(), card);

//         if (sourceName->text().isEmpty())
//             sourceName->setText(folderPath);

//         sourceName->setObjectName("sourceName");

//         auto* sourcePath = new QLabel(folderPath, card);
//         sourcePath->setObjectName("sourcePath");
//         sourcePath->setWordWrap(true);

//         infoLayout->addWidget(sourceName);
//         infoLayout->addWidget(sourcePath);

//         auto* removeButton = new QPushButton(card);
//         removeButton->setObjectName("removeButton");
//         removeButton->setIcon(QIcon("assets/icons/lightTrash.png"));
//         removeButton->setIconSize(QSize(20, 20));
//         removeButton->setCursor(Qt::PointingHandCursor);
//         removeButton->setFixedSize(40, 40);
//         removeButton->setToolTip("Remove source");

//         connect(
//             removeButton, &QPushButton::clicked, this, [this, sourceType, sourceId, folderPath]() {
//                 removeSource(sourceType, sourceId, folderPath);
//             }
//         );

//         cardLayout->addLayout(infoLayout, 1);
//         cardLayout->addWidget(removeButton);
//         sourcesLayout->addWidget(card);
//     }

//     query.finish();
//     sourceCountLabel->setText(QString("%1 sources").arg(sourceCount));

//     if (sourceCount == 0)
//     {
//         auto* emptyLabel = new QLabel(
//             "No sources registered yet.\nAdd a local or network folder to get started.",
//             sourcesContainer
//         );

//         emptyLabel->setAlignment(Qt::AlignCenter);
//         emptyLabel->setMinimumHeight(120);
//         emptyLabel->setStyleSheet(R"(
//             QLabel {
//                 color: #9BA3B8;
//                 font-size: 13px;
//                 background: transparent;
//             }
//         )");

//         sourcesLayout->addWidget(emptyLabel);
//     }
// }

// void SettingsPage::removeSource(
//     const QString& sourceType, int sourceId, const QString& folderPath
// )
// {
//     QString mediaName;

//     if (sourceType == "series")
//     {
//         mediaName = "series";
//     }
//     else if (sourceType == "music")
//     {
//         mediaName = "music";
//     }
//     else
//     {
//         mediaName = "movie";
//     }

//     const QString confirmationText = QString(
//                                          "Are you sure you want to remove this %1 source?\n\n%2\n\n"
//                                          "Its indexed media will also be removed from the library."
//     )
//                                          .arg(mediaName, folderPath);

//     const auto confirmation = QMessageBox::question(
//         this,
//         "Remove Media Source",
//         confirmationText,
//         QMessageBox::Yes | QMessageBox::No,
//         QMessageBox::No
//     );

//     if (confirmation != QMessageBox::Yes)
//         return;

//     if (!database_.transaction())
//     {
//         QMessageBox::warning(this, "Database Error", database_.lastError().text());
//         return;
//     }

//     QSqlQuery query(database_);
//     bool success = true;
//     QString errorMessage;

//     if (sourceType == "series")
//     {
//         query.prepare(
//             "DELETE FROM episodes WHERE series_id IN "
//             "(SELECT id FROM series WHERE source_id = :sourceId)"
//         );
//         query.bindValue(":sourceId", sourceId);

//         if (!query.exec())
//         {
//             success = false;
//             errorMessage = query.lastError().text();
//         }

//         if (success)
//         {
//             query.prepare("DELETE FROM series WHERE source_id = :sourceId");
//             query.bindValue(":sourceId", sourceId);

//             if (!query.exec())
//             {
//                 success = false;
//                 errorMessage = query.lastError().text();
//             }
//         }

//         if (success)
//         {
//             query.prepare("DELETE FROM series_sources WHERE id = :sourceId");
//             query.bindValue(":sourceId", sourceId);

//             if (!query.exec())
//             {
//                 success = false;
//                 errorMessage = query.lastError().text();
//             }
//         }
//     }
//     else if (sourceType == "music")
//     {
//         query.prepare("DELETE FROM music_tracks WHERE source_id = :sourceId");
//         query.bindValue(":sourceId", sourceId);

//         if (!query.exec())
//         {
//             success = false;
//             errorMessage = query.lastError().text();
//         }

//         if (success)
//         {
//             query.prepare("DELETE FROM music_sources WHERE id = :sourceId");
//             query.bindValue(":sourceId", sourceId);

//             if (!query.exec())
//             {
//                 success = false;
//                 errorMessage = query.lastError().text();
//             }
//         }
//     }
//     else
//     {
//         query.prepare("DELETE FROM movies WHERE source_id = :sourceId");
//         query.bindValue(":sourceId", sourceId);

//         if (!query.exec())
//         {
//             success = false;
//             errorMessage = query.lastError().text();
//         }

//         if (success)
//         {
//             query.prepare("DELETE FROM movie_sources WHERE id = :sourceId");
//             query.bindValue(":sourceId", sourceId);

//             if (!query.exec())
//             {
//                 success = false;
//                 errorMessage = query.lastError().text();
//             }
//         }
//     }

//     if (!success)
//     {
//         database_.rollback();
//         QMessageBox::warning(this, "Removal Failed", errorMessage);
//         return;
//     }

//     if (!database_.commit())
//     {
//         database_.rollback();
//         QMessageBox::warning(this, "Database Error", database_.lastError().text());
//         return;
//     }

//     refreshSources();

//     QMessageBox::information(
//         this, "Source Removed", "The media source has been removed from your library."
//     );
// }

// void SettingsPage::setActiveSection(
//     const QString& section
// )
// {
//     if (sidebar_)
//         sidebar_->setActiveSection(section);
// }
