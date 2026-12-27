#ifndef SIDEBAR_HPP
#define SIDEBAR_HPP

#include <QList>
#include <QString>
#include <QWidget>

class QPushButton;

class Sidebar : public QWidget
{
    Q_OBJECT

public:

    explicit Sidebar(QWidget* parent = nullptr);

    void setActiveSection(const QString& section);

signals:
    void navigationRequested(const QString& section);
    void profileRequested();
    void logoutRequested();

private:

    void setupUI();
    void setActiveNav(const QString& section);

    QList<QPushButton*> navButtons_;
    QString currentSection_ = "Home";
};

#endif
