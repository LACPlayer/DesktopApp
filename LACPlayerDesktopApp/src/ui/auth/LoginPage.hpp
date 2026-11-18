#ifndef LOGINPAGE_HPP
#define LOGINPAGE_HPP

#include <QWidget>

class QLineEdit;
class QPushButton;
class QLabel;

class LoginPage : public QWidget
{
    Q_OBJECT

public:
    explicit LoginPage(QWidget *parent = nullptr);
    void showError(const QString& message);
    void clearError();

signals:
    void loginRequested(const QString& username, const QString& password);
    void registerRequested();

private:
    QLineEdit *username_;
    QLineEdit *password_;
    QPushButton *loginButton_;
    QPushButton *registerButton_;
    QLabel *errorLabel_;
};

#endif