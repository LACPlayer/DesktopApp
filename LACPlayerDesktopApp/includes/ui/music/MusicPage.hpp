#ifndef MUSICPAGE_HPP
#define MUSICPAGE_HPP

#include <QWidget>
#include <QString>
#include <QSqlDatabase>
#include <QVariantList>
#include <memory>

class Sidebar;
class MusicManager;
class QQuickWidget;

class MusicPage : public QWidget
{
    Q_OBJECT
    Q_PROPERTY(QVariantList tracks READ tracks NOTIFY tracksChanged)
    Q_PROPERTY(bool scanning READ scanning NOTIFY scanningChanged)

public:
    explicit MusicPage(QSqlDatabase &database, QWidget *parent = nullptr);
    ~MusicPage() override;
    void setActiveSection(const QString &section);
    QVariantList tracks() const { return tracks_; }
    bool scanning() const { return scanning_; }

public slots:
    void scanMusic();
    void refreshTracks();

signals:
    void tracksChanged();
    void scanningChanged();
    void navigationRequested(const QString &section);
    void profileRequested();
    void logoutRequested();

private:
    void setupUI();
    bool loadTracks(QString *errorMessage);

    QSqlDatabase database_;
    std::unique_ptr<MusicManager> musicManager_;
    Sidebar *sidebar_ = nullptr;
    QQuickWidget *quickWidget_ = nullptr;
    QVariantList tracks_;
    bool scanning_ = false;
};

#endif
