#ifndef SERIESPAGE_HPP
#define SERIESPAGE_HPP

#include <QSqlDatabase>
#include <QString>
#include <QWidget>

class QPushButton;
class QGridLayout;
class QLabel;
class Sidebar;
class SerieManager;

class SeriesPage : public QWidget
{
    Q_OBJECT

public:

    explicit SeriesPage(QSqlDatabase& database, QWidget* parent = nullptr);
    void setActiveSection(const QString& section);

public slots:
    void refreshSeries();

signals:
    void navigationRequested(const QString& section);
    void profileRequested();
    void logoutRequested();

private:

    void setupUI();
    void scanSeries();
    void displaySeries();

    Sidebar* sidebar_ = nullptr;
    SerieManager* serieManager_ = nullptr;
    QPushButton* scanSeriesButton_ = nullptr;
    QLabel* seriesCountLabel_ = nullptr;
    QWidget* seriesContainer_ = nullptr;
    QGridLayout* seriesGrid_ = nullptr;
};

#endif
