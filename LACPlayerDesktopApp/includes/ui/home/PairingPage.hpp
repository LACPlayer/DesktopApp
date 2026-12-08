#ifndef PAIRINGPAGE_HPP
#define PAIRINGPAGE_HPP

#include <QDialog>

class QLabel;
class QPushButton;
class QTimer;
class PairingManager;

class PairingPage : public QDialog
{
    Q_OBJECT

public:
    explicit PairingPage(PairingManager &pairingManager,
                           QWidget *parent = nullptr);

private slots:
    void updateCountdown();
    void regenerateCode();

private:
    void setupUI();

    PairingManager &pairingManager_;

    QLabel *codeLabel_ = nullptr;
    QLabel *statusLabel_ = nullptr;
    QLabel *countdownLabel_ = nullptr;
    QPushButton *regenerateButton_ = nullptr;
    QTimer *timer_ = nullptr;
};

#endif
