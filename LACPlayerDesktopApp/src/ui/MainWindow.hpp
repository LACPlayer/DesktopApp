#ifndef MAINWINDOW_HPP
#define MAINWINDOW_HPP

#include <QMainWindow>

class AuthManager;
class LoginPage;
class RegisterPage;
class QStackedWidget;

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(
        AuthManager& authManager,
        QWidget *parent = nullptr
        );

private:
    void handleLogin(
        const QString& username,
        const QString& password
        );

    void handleRegister(
        const QString& firstName,
        const QString& lastName,
        const QString& email,
        const QString& username,
        const QString& password,
        const QString& confirmPassword
        );

    AuthManager& authManager_;
    QStackedWidget *stackedWidget_;
    LoginPage *loginPage_;
    RegisterPage *registerPage_;
};

#endif