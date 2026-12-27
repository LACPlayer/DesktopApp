#ifndef SMBCONNECTIONDIALOG_HPP
#define SMBCONNECTIONDIALOG_HPP

#include <QDialog>

class QLineEdit;

class SmbConnectionDialog : public QDialog
{
    Q_OBJECT

public:

    explicit SmbConnectionDialog(QWidget* parent = nullptr);
    QString serverAddress() const;
    QString shareName() const;
    QString username() const;

private:

    QLineEdit* serverAddressInput_;
    QLineEdit* shareNameInput_;
    QLineEdit* usernameInput_;

    void setupUI();
    void validateInput();
};

#endif
