#include "../../../includes/ui/movies/SmbConnectionDialog.hpp"

#include <QDialogButtonBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QVBoxLayout>

SmbConnectionDialog::SmbConnectionDialog(
    QWidget* parent
)
    : QDialog(parent)
    , serverAddressInput_(nullptr)
    , shareNameInput_(nullptr)
    , usernameInput_(nullptr)
{
    setupUI();
}

void SmbConnectionDialog::setupUI()
{
    setWindowTitle("Connect to network share");
    setMinimumWidth(420);
    setModal(true);

    auto* mainLayout = new QVBoxLayout(this);

    auto* titleLabel = new QLabel("Connect to SMB Network Share", this);
    titleLabel->setStyleSheet(
        "font-size: 18px;"
        "font-weight: bold;"
    );

    auto* descriptionLabel =
        new QLabel("Enter the connection details of your network share.", this);

    auto* formLayout = new QFormLayout();

    serverAddressInput_ = new QLineEdit(this);
    serverAddressInput_->setPlaceholderText("localhost");

    shareNameInput_ = new QLineEdit(this);
    shareNameInput_->setPlaceholderText("Shared folder name");

    usernameInput_ = new QLineEdit(this);
    usernameInput_->setPlaceholderText("SMB username");

    formLayout->addRow("Server address:", serverAddressInput_);
    formLayout->addRow("Share name:", shareNameInput_);
    formLayout->addRow("Username:", usernameInput_);

    auto* buttonBox = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);

    buttonBox->button(QDialogButtonBox::Ok)->setText("Connect");

    mainLayout->addWidget(titleLabel);
    mainLayout->addWidget(descriptionLabel);
    mainLayout->addSpacing(12);
    mainLayout->addLayout(formLayout);
    mainLayout->addSpacing(12);
    mainLayout->addWidget(buttonBox);

    connect(buttonBox, &QDialogButtonBox::accepted, this, &SmbConnectionDialog::validateInput);
    connect(buttonBox, &QDialogButtonBox::rejected, this, &QDialog::reject);
}

auto SmbConnectionDialog::serverAddress() const -> QString
{
    return serverAddressInput_->text().trimmed();
}

auto SmbConnectionDialog::shareName() const -> QString
{
    return shareNameInput_->text().trimmed();
}

auto SmbConnectionDialog::username() const -> QString
{
    return usernameInput_->text().trimmed();
}

void SmbConnectionDialog::validateInput()
{
    if (serverAddress().isEmpty() || shareName().isEmpty() || username().isEmpty())
    {
        return;
    }
    accept();
}
