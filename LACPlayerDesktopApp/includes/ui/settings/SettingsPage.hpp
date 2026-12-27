#ifndef SETTINGSPAGE_HPP
#define SETTINGSPAGE_HPP

#include <QSqlDatabase>
#include <QString>
#include <QWidget>
#include <functional>

class QPushButton;
class QVBoxLayout;
class QLabel;
class Sidebar;
class MovieManager;
class SerieManager;
class MusicManager;
class NetworkSourceManager;

class SettingsPage : public QWidget
{
    Q_OBJECT

public:

    explicit SettingsPage(QSqlDatabase& database, QWidget* parent = nullptr);
    void setActiveSection(const QString& section);

public slots:
    void refreshSources();

signals:
    void navigationRequested(const QString& section);
    void profileRequested();
    void logoutRequested();

private:

    void setupUI();
    QWidget* createAccordionSection(const QString& title, QWidget* content, bool expanded);

    QWidget* createSourceGroup(
        const QString& title,
        const QString& description,
        QPushButton*& addLocalButton,
        QPushButton*& addNetworkButton,
        QLabel*& sourceCountLabel,
        QWidget*& sourcesContainer,
        QVBoxLayout*& sourcesLayout,
        const std::function<void()>& addLocalAction,
        const std::function<void()>& addNetworkAction
    );

    void addLocalFolder(const QString& sourceType);
    void addNetworkFolder(const QString& sourceType);
    void displaySources();

    void displaySourceList(
        const QString& tableName,
        const QString& sourceType,
        QWidget* sourcesContainer,
        QVBoxLayout* sourcesLayout,
        QLabel* sourceCountLabel
    );

    void removeSource(const QString& sourceType, int sourceId, const QString& folderPath);

    Sidebar* sidebar_ = nullptr;

    MovieManager* movieManager_ = nullptr;
    SerieManager* serieManager_ = nullptr;
    MusicManager* musicManager_ = nullptr;
    NetworkSourceManager* networkSourceManager_ = nullptr;

    QSqlDatabase database_;

    QPushButton* addMovieLocalButton_ = nullptr;
    QPushButton* addMovieNetworkButton_ = nullptr;
    QWidget* movieSourcesContainer_ = nullptr;
    QVBoxLayout* movieSourcesLayout_ = nullptr;
    QLabel* movieSourceCountLabel_ = nullptr;

    QPushButton* addSeriesLocalButton_ = nullptr;
    QPushButton* addSeriesNetworkButton_ = nullptr;
    QWidget* seriesSourcesContainer_ = nullptr;
    QVBoxLayout* seriesSourcesLayout_ = nullptr;
    QLabel* seriesSourceCountLabel_ = nullptr;

    QPushButton* addMusicLocalButton_ = nullptr;
    QPushButton* addMusicNetworkButton_ = nullptr;
    QWidget* musicSourcesContainer_ = nullptr;
    QVBoxLayout* musicSourcesLayout_ = nullptr;
    QLabel* musicSourceCountLabel_ = nullptr;
};

#endif
