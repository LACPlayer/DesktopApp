#ifndef MUSICPAGE_HPP
#define MUSICPAGE_HPP

#include <QWidget>
#include <QString>
#include <QSqlDatabase>
#include <QVariantList>

class Sidebar;
class MusicManager;
class QQuickWidget;

class MusicPage : public QWidget
{
    Q_OBJECT

public:
    explicit MusicPage(QSqlDatabase &database, QWidget *parent = nullptr);
    void setActiveSection(const QString &section);

public slots:
    void scanMusic();
    void refreshTracks();

signals:
    void navigationRequested(const QString &section);
    void profileRequested();
    void logoutRequested();

private:
    void setupUI();
    void loadTracks();

    Sidebar *sidebar_ = nullptr;
    MusicManager *musicManager_ = nullptr;
    QQuickWidget *quickWidget_ = nullptr;
    QSqlDatabase database_;
    QVariantList tracks_;
};

#endif
