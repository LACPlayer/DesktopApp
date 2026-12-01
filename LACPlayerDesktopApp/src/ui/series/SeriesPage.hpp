#ifndef SERIESPAGE_HPP
#define SERIESPAGE_HPP

#include <QWidget>
#include <QString>

class QPushButton;
class QGridLayout;
class QLabel;
class Sidebar;

class SeriesPage : public QWidget
{
    Q_OBJECT

public:
    explicit SeriesPage(QWidget *parent = nullptr);

    void setActiveSection(const QString &section);

signals:
    void navigationRequested(const QString &section);
    void profileRequested();
    void logoutRequested();

private:
    void setupUI();
    void displaySeries();

    Sidebar *sidebar_ = nullptr;
    QPushButton *addSeriesButton_ = nullptr;
    QLabel *seriesCountLabel_ = nullptr;
    QWidget *seriesContainer_ = nullptr;
    QGridLayout *seriesGrid_ = nullptr;
};

#endif
