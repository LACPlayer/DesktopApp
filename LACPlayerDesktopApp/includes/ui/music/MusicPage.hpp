#ifndef MUSICPAGE_HPP
#define MUSICPAGE_HPP

#include <QWidget>
#include <QString>

class QPushButton;
class QGridLayout;
class QLabel;
class QWidget;
class Sidebar;

class MusicPage : public QWidget
{
    Q_OBJECT

public:
    explicit MusicPage(QWidget *parent = nullptr);
    void setActiveSection(const QString &section);

signals:
    void navigationRequested(const QString &section);
    void profileRequested();
    void logoutRequested();

private:
    void setupUI();
    void displayMusic();

    Sidebar *sidebar_ = nullptr;
    QPushButton *addMusicButton_ = nullptr;
    QLabel *musicCountLabel_ = nullptr;
    QWidget *musicContainer_ = nullptr;
    QGridLayout *musicGrid_ = nullptr;
};

#endif