#ifndef PODCASTSPAGE_HPP
#define PODCASTSPAGE_HPP

#include "../../../includes/core/PodcastManager.hpp"

#include <QSqlDatabase>
#include <QString>
#include <QWidget>

class QPushButton;
class QGridLayout;
class QLabel;
class QScrollArea;
class Sidebar;

class PodcastsPage : public QWidget
{
    Q_OBJECT

public:

    explicit PodcastsPage(QSqlDatabase& database, QWidget* parent = nullptr);
    void setActiveSection(const QString& section);

signals:
    void navigationRequested(const QString& section);
    void profileRequested();
    void logoutRequested();

private:

    void setupUI();
    void displayPodcasts();
    void subscribeToPodcast();
    void loadPodcasts();

    Sidebar* sidebar_ = nullptr;
    QGridLayout* podcastGrid_ = nullptr;
    PodcastManager podcastManager_;
    QPushButton* subscribeButton_ = nullptr;
    QLabel* podcastCountLabel_ = nullptr;
    QWidget* podcastContainer_ = nullptr;
};

#endif
