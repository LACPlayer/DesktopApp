// #include "../../../includes/ui/home/HomePage.hpp"

// #include "../../../includes/ui/common/SideBar.hpp"

// #include <QFrame>
// #include <QLabel>
// #include <QPixmap>
// #include <QPushButton>
// #include <QScrollArea>
// #include <QSizePolicy>
// #include <QVBoxLayout>

// HomePage::HomePage(
//     QWidget* parent
// )
//     : QWidget(parent)
// {
//     // setWindowTitle("LACPlayer - Dashboard");
//     // setStyleSheet("");

//     // auto *rootLayout = new QHBoxLayout(this);
//     // rootLayout->setContentsMargins(0, 0, 0, 0);
//     // rootLayout->setSpacing(0);

//     // setObjectName("homePage");
//     // sidebar_ = new Sidebar(this);

//     connect(sidebar_, &Sidebar::navigationRequested, this, &HomePage::navigationRequested);
//     connect(sidebar_, &Sidebar::profileRequested, this, &HomePage::profileRequested);
//     connect(sidebar_, &Sidebar::logoutRequested, this, &HomePage::logoutRequested);

//     // rootLayout->addWidget(sidebar_);

//     // auto *scrollArea = new QScrollArea(this);
//     // scrollArea->setWidgetResizable(true);
//     // scrollArea->setFrameShape(QFrame::NoFrame);
//     // scrollArea->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);

//     // scrollArea->setStyleSheet(R"(
//     // QScrollArea {
//     //     background-color: #1D202C; border: none;
//     // }
//     // QScrollBar:vertical {
//     //    background: #1D202C;
//     //    width: 8px;
//     //    margin: 0px;
//     // }
//     // QScrollBar::handle:vertical {
//     //    background: #353B4F;
//     //    border-radius: 4px;
//     //    min-height: 24px;
//     // }
//     // QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical {
//     //    height: 0px;
//     // }
//     //)");

//     // scrollArea->setWidget(buildMainContent());
//     // rootLayout->addWidget(scrollArea, 1);

//     // sidebar_->setActiveSection("Home");
// }

// QWidget* HomePage::buildMainContent()
// {
//     // auto *container = new QWidget();
//     // container->setStyleSheet("background-color: #1D202C;");

//     // auto *mainLayout = new QVBoxLayout(container);
//     // mainLayout->setContentsMargins(36, 32, 36, 36);
//     // mainLayout->setSpacing(24);

//     // auto *headerLayout = new QHBoxLayout();

//     // auto *titleBox = new QVBoxLayout();
//     // titleBox->setSpacing(4);

//     // greetingLabel_ = new QLabel("Hello User", container);
//     // greetingLabel_->setStyleSheet(
//     //     "font-size: 28px;"
//     //     "font-weight: 700;"
//     //     "color: #FFFFFF;"
//     //     "background: transparent;"
//     //);

//     // titleBox->addWidget(greetingLabel_);

//     // auto *joinRemoteBtn = new QPushButton("Join Remote", container);
//     // joinRemoteBtn->setCursor(Qt::PointingHandCursor);
//     // joinRemoteBtn->setFixedSize(150, 38);

//     // joinRemoteBtn->setStyleSheet(R"(
//     // QPushButton {
//     //    background-color: #757E93;
//     //    color: #FFFFFF;
//     //    border: none;
//     //    border-radius: 10px;
//     //    font-size: 13px;
//     //    font-weight: 700;
//     // }
//     // QPushButton:hover {
//     //     background-color: #898ea7;
//     // }
//     // QPushButton:pressed {
//     //     background-color: #616777;
//     //     color: #FFFFFF;
//     // }
//     //)");

//     connect(joinRemoteBtn, &QPushButton::clicked, this, &HomePage::joinRemoteRequested);

//     // headerLayout->addLayout(titleBox);
//     // headerLayout->addStretch(1);
//     // headerLayout->addWidget(joinRemoteBtn, 0, Qt::AlignVCenter);

//     // mainLayout->addLayout(headerLayout);
//     mainLayout->addWidget(buildNowPlayingBanner());

//     // auto *sectionHeader = new QHBoxLayout();
//     // auto *sectionTitle = new QLabel("Progress", container);
//     // sectionTitle->setStyleSheet(
//     //"font-size: 18px;"
//     //"font-weight: 600;"
//     //"color: #FFFFFF;"
//     //"background: transparent;"
//     //);

//     // auto *viewAllBtn = new QPushButton("View all activity  ->", container);
//     // viewAllBtn->setCursor(Qt::PointingHandCursor);

//     // viewAllBtn->setStyleSheet(R"(
//     //     QPushButton {
//     //        background: transparent;
//     //        color: #757E93;
//     //        border: none;
//     //        font-size: 12px;
//     //     }
//     //     QPushButton:hover {
//     //         color: #C7C9D3;
//     //     }
//     //)");

//     connect(viewAllBtn, &QPushButton::clicked, this, &HomePage::viewAllActivityRequested);

//     // sectionHeader->addWidget(sectionTitle);
//     // sectionHeader->addStretch(1);
//     // sectionHeader->addWidget(viewAllBtn);

//     // mainLayout->addLayout(sectionHeader);
//     // mainLayout->addStretch(1);

//     // return container;
// }

// QWidget* HomePage::buildNowPlayingBanner()
// {
//     auto* banner = new QFrame(this);
//     banner->setObjectName("nowPlayingBanner");
//     banner->setFixedHeight(175);

//     banner->setStyleSheet(R"(
//         #nowPlayingBanner {
//            background-color: #2b2d42;
//            border: 1px solid #353B4F;
//            border-radius: 14px;
//         }
//     )");

//     auto* layout = new QHBoxLayout(banner);
//     layout->setContentsMargins(24, 20, 24, 20);
//     layout->setSpacing(20);

//     auto* playBtn = new QPushButton("▶", banner);
//     playBtn->setCursor(Qt::PointingHandCursor);
//     playBtn->setFixedSize(46, 46);

//     playBtn->setStyleSheet(R"(
//         QPushButton {
//            background-color: #C7C9D3;
//            color: #1D202C;
//            border: none;
//            border-radius: 23px;
//            font-size: 15px;
//            padding-left: 2px;
//         }
//         QPushButton:hover {
//             background-color: #FFFFFF;
//         }
//         QPushButton:pressed {
//             background-color: #757E93;
//         }
//     )");

//     connect(playBtn, &QPushButton::clicked, this, &HomePage::playNowRequested);

//     auto* textLayout = new QVBoxLayout();
//     textLayout->setSpacing(4);

//     nowPlayingCategory_ = new QLabel("CONTINUE WATCHING", banner);

//     nowPlayingCategory_->setStyleSheet(
//         "font-size: 10px;"
//         "font-weight: 700;"
//         "letter-spacing: 1px;"
//         "color: #C7C9D3;"
//         "background: transparent;"
//     );

//     nowPlayingTitle_ = new QLabel("Now Playing", banner);

//     nowPlayingTitle_->setStyleSheet(
//         "font-size: 24px;"
//         "font-weight: 700;"
//         "color: #FFFFFF;"
//         "background: transparent;"
//     );

//     nowPlayingMeta_ = new QLabel("Beyond the Peaks · 42 min remaining", banner);

//     nowPlayingMeta_->setStyleSheet(
//         "font-size: 12px;"
//         "color: #C7C9D3;"
//         "background: transparent;"
//     );

//     textLayout->addStretch(1);
//     textLayout->addWidget(nowPlayingCategory_);
//     textLayout->addWidget(nowPlayingTitle_);
//     textLayout->addWidget(nowPlayingMeta_);
//     textLayout->addStretch(1);

//     nowPlayingBg_ = new QLabel(banner);
//     nowPlayingBg_->setFixedSize(260, 125);
//     nowPlayingBg_->setAlignment(Qt::AlignCenter);

//     nowPlayingBg_->setStyleSheet(
//         "background-color: #353B4F;"
//         "color: #C7C9D3;"
//         "border-radius: 10px;"
//         "font-size: 11px;"
//     );

//     nowPlayingBg_->setText("BANNER PREVIEW");

//     layout->addWidget(playBtn, 0, Qt::AlignVCenter);
//     layout->addLayout(textLayout, 1);
//     layout->addWidget(nowPlayingBg_, 0, Qt::AlignVCenter);

//     return banner;
// }

// void HomePage::setUsername(
//     const QString& username
// )
// {
//     if (!greetingLabel_)
//     {
//         return;
//     }

//     const QString clean = username.trimmed();

//     greetingLabel_->setText(clean.isEmpty() ? "Hello User" : QString("Hello %1").arg(clean));
// }

// void HomePage::setNowPlaying(
//     const QString& category, const QString& title, const QString& meta, const QString& imagePath
// )
// {
//     if (nowPlayingCategory_)
//     {
//         nowPlayingCategory_->setText(category.toUpper());
//     }

//     if (nowPlayingTitle_)
//     {
//         nowPlayingTitle_->setText(title);
//     }

//     if (nowPlayingMeta_)
//     {
//         nowPlayingMeta_->setText(meta);
//     }

//     if (nowPlayingBg_ && !imagePath.isEmpty())
//     {
//         QPixmap pix(imagePath);

//         if (!pix.isNull())
//         {
//             nowPlayingBg_->setPixmap(pix.scaled(
//                 nowPlayingBg_->size(), Qt::KeepAspectRatioByExpanding, Qt::SmoothTransformation
//             ));
//         }
//         else
//         {
//             nowPlayingBg_->setText(title);
//         }
//     }
// }

// void HomePage::setActiveSection(
//     const QString& section
// )
// {
//     if (sidebar_)
//     {
//         sidebar_->setActiveSection(section);
//     }
// }
