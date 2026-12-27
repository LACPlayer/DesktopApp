#ifndef MOVIESPAGE_HPP
#define MOVIESPAGE_HPP

#include <QSqlDatabase>
#include <QString>
#include <QWidget>

class QPushButton;
class QGridLayout;
class QLabel;
class Sidebar;
class MovieManager;

class MoviesPage : public QWidget
{
    Q_OBJECT

public:

    explicit MoviesPage(QSqlDatabase& database, QWidget* parent = nullptr);
    void setActiveSection(const QString& section);

public slots:
    void refreshMovies();

signals:
    void navigationRequested(const QString& section);
    void profileRequested();
    void logoutRequested();

private:

    void setupUI();
    void scanMovies();
    void displayMovies();

    Sidebar* sidebar_ = nullptr;
    MovieManager* movieManager_ = nullptr;
    QPushButton* scanMoviesButton_ = nullptr;
    QLabel* movieCountLabel_ = nullptr;
    QWidget* movieContainer_ = nullptr;
    QGridLayout* movieGrid_ = nullptr;
};

#endif
