#ifndef HOMEPAGE_HPP
#define HOMEPAGE_HPP

#include <QWidget>
#include <QString>

class QLabel;
class Sidebar;

class HomePage : public QWidget
{
    Q_OBJECT

public:
    explicit HomePage(QWidget *parent = nullptr);

    void setUsername(const QString &username);
    void setActiveSection(const QString &section);

    void setNowPlaying(const QString &category,
                       const QString &title,
                       const QString &meta,
                       const QString &imagePath = QString());

signals:
    void navigationRequested(const QString &section);
    void joinRemoteRequested();
    void playNowRequested();
    void viewAllActivityRequested();
    void profileRequested();
    void logoutRequested();

private:
    QWidget* buildMainContent();
    QWidget* buildNowPlayingBanner();

    Sidebar *sidebar_ = nullptr;
    QLabel *greetingLabel_ = nullptr;
    QLabel *nowPlayingCategory_ = nullptr;
    QLabel *nowPlayingTitle_ = nullptr;
    QLabel *nowPlayingMeta_ = nullptr;
    QLabel *nowPlayingBg_ = nullptr;
};

#endif