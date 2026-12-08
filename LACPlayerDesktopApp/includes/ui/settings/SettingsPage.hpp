#ifndef SETTINGSPAGE_HPP
#define SETTINGSPAGE_HPP

#include <QWidget>
#include <QSqlDatabase>
#include <QString>

class QPushButton;
class QVBoxLayout;
class QLabel;
class Sidebar;
class MovieManager;
class NetworkSourceManager;

class SettingsPage : public QWidget
{
    Q_OBJECT

public:
    explicit SettingsPage(QSqlDatabase &database, QWidget *parent = nullptr);
    void setActiveSection(const QString &section);

public slots:
    void refreshSources();

signals:
    void navigationRequested(const QString &section);
    void profileRequested();
    void logoutRequested();

private:
    void setupUI();
    QWidget *createAccordionSection(const QString &title, QWidget *content, bool expanded);
    void addLocalFolder();
    void addNetworkFolder();
    void removeSource(int sourceId, const QString &folderPath);
    void displaySources();

    Sidebar *sidebar_ = nullptr;
    MovieManager *movieManager_ = nullptr;
    QSqlDatabase database_;
    NetworkSourceManager *networkSourceManager_ = nullptr;
    QPushButton *addLocalButton_ = nullptr;
    QPushButton *addNetworkButton_ = nullptr;
    QWidget *sourcesContainer_ = nullptr;
    QVBoxLayout *sourcesLayout_ = nullptr;
    QLabel *sourceCountLabel_ = nullptr;
};

#endif