#ifndef REGISTERPAGE_HPP
#define REGISTERPAGE_HPP

#include <QWidget>

class QLineEdit;
class QPushButton;
class QLabel;

class RegisterPage : public QWidget
{
    Q_OBJECT

public:
    explicit RegisterPage(QWidget *parent = nullptr);

    void showError(const QString& message);
    void clearError();

signals:
    void registerRequested(
        const QString& firstName,
        const QString& lastName,
        const QString& email,
        const QString& username,
        const QString& password,
        const QString& confirmPassword
        );

    void loginRequested();

private:
    QLineEdit *firstName_;
    QLineEdit *lastName_;
    QLineEdit *email_;
    QLineEdit *username_;
    QLineEdit *password_;
    QLineEdit *confirmPassword_;

    QPushButton *registerButton_;
    QPushButton *loginButton_;

    QLabel *errorLabel_;
};

#endif
