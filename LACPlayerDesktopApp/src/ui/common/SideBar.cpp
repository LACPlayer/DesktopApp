#include "SideBar.hpp"

#include <QVBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QFrame>
#include <QSizePolicy>

Sidebar::Sidebar(QWidget *parent)
    : QWidget(parent)
{
    setupUI();
    setActiveNav("Home");
}

void Sidebar::setupUI()
{
    setObjectName("sidebar");
    setAttribute(Qt::WA_StyledBackground, true);
    setFixedWidth(220);

    setStyleSheet(R"(
        #sidebar {
            background-color: #2b2d42;
            border-right: 1px solid #353B4F;
        }

        #sidebar QLabel {
            background: transparent;
        }
    )");
    
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(20, 28, 20, 24);
    layout->setSpacing(6);

    auto *brandLabel = new QLabel("LACPlayer", this);
    brandLabel->setStyleSheet(
        "font-size: 20px;"
        "font-weight: 700;"
        "color: #FFFFFF;"
        "background: transparent;"
    );

    auto *accentBar = new QFrame(this);
    accentBar->setFixedSize(22, 3);
    accentBar->setStyleSheet(
        "background-color: #C7C9D3;"
        "border-radius: 1px;"
    );

    auto *libraryHeader = new QLabel("LIBRARY", this);
    libraryHeader->setStyleSheet(
        "font-size: 10px;"
        "font-weight: 700;"
        "color: #757E93;"
        "background: transparent;"
        "margin-top: 18px;"
        "margin-bottom: 6px;"
    );

    layout->addWidget(brandLabel);
    layout->addSpacing(6);
    layout->addWidget(accentBar);
    layout->addWidget(libraryHeader);

    const QStringList navItems = {
        "Home",
        "Movies",
        "Series",
        "Music",
        "Podcasts",
        "Extensions",
        "Settings"
    };

    for (const QString &item : navItems) {

        auto *btn = new QPushButton(item, this);

        btn->setProperty("navName", item);
        btn->setCursor(Qt::PointingHandCursor);
        btn->setSizePolicy(
            QSizePolicy::Expanding,
            QSizePolicy::Fixed
        );
        btn->setFixedHeight(38);

        connect(btn, &QPushButton::clicked,
                this, [this, item]() {
            setActiveNav(item);
            emit navigationRequested(item);
        });

        navButtons_.append(btn);
        layout->addWidget(btn);
    }

    layout->addStretch(1);

    auto *profileBtn = new QPushButton("Profile", this);

    profileBtn->setCursor(Qt::PointingHandCursor);
    profileBtn->setStyleSheet(
        "QPushButton {"
        "   text-align: left;"
        "   background: transparent;"
        "   color: #C7C9D3;"
        "   border: none;"
        "   padding: 6px 10px;"
        "   font-size: 13px;"
        "}"
        "QPushButton:hover {"
        "   color: #FFFFFF;"
        "}"
    );

    connect(profileBtn, &QPushButton::clicked, this, &Sidebar::profileRequested);

    auto *logoutBtn = new QPushButton("Logout", this);

    logoutBtn->setCursor(Qt::PointingHandCursor);
    logoutBtn->setStyleSheet(
        "QPushButton {"
        "   text-align: left;"
        "   background: transparent;"
        "   color: #757E93;"
        "   border: none;"
        "   padding: 6px 10px;"
        "   font-size: 13px;"
        "}"
        "QPushButton:hover {"
        "   color: #FFFFFF;"
        "}"
    );

    connect(logoutBtn, &QPushButton::clicked, this, &Sidebar::logoutRequested);

    layout->addWidget(profileBtn);
    layout->addWidget(logoutBtn);
}

void Sidebar::setActiveNav(const QString &section)
{
    currentSection_ = section;

    for (QPushButton *btn : navButtons_) {
        const bool active = btn->property("navName").toString() == section;

        if (active) {
            btn->setStyleSheet(
                "QPushButton {"
                "   text-align: left;"
                "   background-color: #353B4F;"
                "   color: #FFFFFF;"
                "   border: none;"
                "   border-left: 3px solid #C7C9D3;"
                "   border-radius: 8px;"
                "   padding: 8px 12px;"
                "   font-size: 13px;"
                "   font-weight: 600;"
                "}"
            );

        } else {
            btn->setStyleSheet(
                "QPushButton {"
                "   text-align: left;"
                "   background: transparent;"
                "   color: #C7C9D3;"
                "   border: none;"
                "   border-radius: 8px;"
                "   padding: 8px 12px;"
                "   font-size: 13px;"
                "}"
                "QPushButton:hover {"
                "   background-color: #272B3A;"
                "   color: #FFFFFF;"
                "}"
            );
        }
    }
}

void Sidebar::setActiveSection(const QString &section)
{
    setActiveNav(section);
}