#ifndef MOVIESPAGE_HPP
#define MOVIESPAGE_HPP

#include <QWidget>
#include <QSqlDatabase>
#include <QString>

#include "../../../includes/core/NetworkSourceManager.hpp"

class QPushButton;
class QGridLayout;
class QLabel;
class QScrollArea;
class Sidebar;
class MovieManager;

class MoviesPage : public QWidget
{
    Q_OBJECT

public:
    explicit MoviesPage(QSqlDatabase &database, QWidget *parent = nullptr);
    void setActiveSection(const QString &section);

public slots:
    void refreshMovies();

signals:
    void navigationRequested(const QString &section);
    void profileRequested();
    void logoutRequested();

private:
    void setupUI();
    void addMovieFolder();
    void addNetworkFolder();
    void displayMovies();

    Sidebar *sidebar_ = nullptr;
    MovieManager *movieManager_ = nullptr;
    QPushButton *addMoviesButton_ = nullptr;
    QPushButton *addNetworkButton_ = nullptr;
    QLabel *movieCountLabel_ = nullptr;
    QWidget *movieContainer_ = nullptr;
    QGridLayout *movieGrid_ = nullptr;
    NetworkSourceManager *networkSourceManager_ = nullptr;

};

#endif