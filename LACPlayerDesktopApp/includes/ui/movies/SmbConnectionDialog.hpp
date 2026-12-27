#ifndef SMBCONNECTIONDIALOG_HPP
#define SMBCONNECTIONDIALOG_HPP

#include <QDialog>

class QLineEdit;

class SmbConnectionDialog : public QDialog
{
    Q_OBJECT

public:

    explicit SmbConnectionDialog(QWidget* parent = nullptr);
    auto serverAddress() const -> QString;
    auto shareName() const -> QString;
    auto username() const -> QString;

private:

    QLineEdit* serverAddressInput_;
    QLineEdit* shareNameInput_;
    QLineEdit* usernameInput_;

    void setupUI();
    void validateInput();
};

#endif
