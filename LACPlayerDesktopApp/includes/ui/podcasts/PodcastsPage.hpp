#ifndef PODCASTSPAGE_HPP
#define PODCASTSPAGE_HPP

#include <QWidget>

class Sidebar;
class QGridLayout;

class PodcastsPage : public QWidget
{
    Q_OBJECT

public:
    explicit PodcastsPage(QWidget *parent = nullptr);

    void setActiveSection(const QString &section);

signals:
    void navigationRequested(const QString &section);
    void profileRequested();
    void logoutRequested();

private:
    void setupUI();
    void displayPodcasts();

    Sidebar *sidebar_;
    QGridLayout *podcastsGrid_;
};

#endif // PODCASTSPAGE_HPP