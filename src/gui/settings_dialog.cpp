#include "settings_dialog.h"
#include "validator.h"

#include <QMessageBox>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>

SettingsDialog::SettingsDialog(Email_Store& store, QWidget* parent)
    : QDialog(parent)
    , email_store_(store)
    , smtp_server_edit_(nullptr)
    , smtp_port_edit_(nullptr)
    , pop3_server_edit_(nullptr)
    , pop3_port_edit_(nullptr)
    , email_address_edit_(nullptr)
    , username_edit_(nullptr)
    , password_edit_(nullptr)
    , save_button_(nullptr)
    , cancel_button_(nullptr)
{
    SetupUi();
    LoadSettings();
}

void SettingsDialog::SetupUi()
{
    setWindowTitle("Account Settings");
    setMinimumWidth(400);

    QVBoxLayout* main_layout = new QVBoxLayout(this);

    // Form layout for settings fields
    QFormLayout* form_layout = new QFormLayout();

    smtp_server_edit_ = new QLineEdit(this);
    smtp_port_edit_ = new QLineEdit(this);
    pop3_server_edit_ = new QLineEdit(this);
    pop3_port_edit_ = new QLineEdit(this);
    email_address_edit_ = new QLineEdit(this);
    username_edit_ = new QLineEdit(this);
    password_edit_ = new QLineEdit(this);
    password_edit_->setEchoMode(QLineEdit::Password);

    form_layout->addRow("SMTP Server:", smtp_server_edit_);
    form_layout->addRow("SMTP Port:", smtp_port_edit_);
    form_layout->addRow("POP3 Server:", pop3_server_edit_);
    form_layout->addRow("POP3 Port:", pop3_port_edit_);
    form_layout->addRow("Email Address:", email_address_edit_);
    form_layout->addRow("Username:", username_edit_);
    form_layout->addRow("Password:", password_edit_);

    main_layout->addLayout(form_layout);

    // Buttons
    QHBoxLayout* button_layout = new QHBoxLayout();
    save_button_ = new QPushButton("Save", this);
    cancel_button_ = new QPushButton("Cancel", this);
    button_layout->addStretch();
    button_layout->addWidget(save_button_);
    button_layout->addWidget(cancel_button_);

    main_layout->addLayout(button_layout);

    connect(save_button_, &QPushButton::clicked, this, &SettingsDialog::onSave);
    connect(cancel_button_, &QPushButton::clicked, this, &SettingsDialog::onCancel);
}

void SettingsDialog::LoadSettings()
{
    std::string error;
    AccountConfig config = email_store_.LoadConfig(error);

    // If LoadConfig returns an empty config (no saved settings), leave fields empty
    if (!error.empty()) {
        // Non-critical: just leave fields empty
        return;
    }

    smtp_server_edit_->setText(QString::fromStdString(config.smtp_server));
    if (config.smtp_port > 0) {
        smtp_port_edit_->setText(QString::number(config.smtp_port));
    }
    pop3_server_edit_->setText(QString::fromStdString(config.pop3_server));
    if (config.pop3_port > 0) {
        pop3_port_edit_->setText(QString::number(config.pop3_port));
    }
    email_address_edit_->setText(QString::fromStdString(config.email_address));
    username_edit_->setText(QString::fromStdString(config.username));
    password_edit_->setText(QString::fromStdString(config.password));
}

void SettingsDialog::onSave()
{
    // Validate SMTP port
    std::string smtp_port_str = smtp_port_edit_->text().toStdString();
    if (!smtp_port_str.empty() && !Validator::IsValidPort(smtp_port_str)) {
        QMessageBox::warning(this, "Invalid Port",
            "SMTP port must be between 1 and 65535.");
        smtp_port_edit_->setFocus();
        return;
    }

    // Validate POP3 port
    std::string pop3_port_str = pop3_port_edit_->text().toStdString();
    if (!pop3_port_str.empty() && !Validator::IsValidPort(pop3_port_str)) {
        QMessageBox::warning(this, "Invalid Port",
            "POP3 port must be between 1 and 65535.");
        pop3_port_edit_->setFocus();
        return;
    }

    // Build AccountConfig from field values
    AccountConfig config;
    config.smtp_server = smtp_server_edit_->text().toStdString();
    config.smtp_port = smtp_port_str.empty() ? 0 : static_cast<uint16_t>(std::stoi(smtp_port_str));
    config.pop3_server = pop3_server_edit_->text().toStdString();
    config.pop3_port = pop3_port_str.empty() ? 0 : static_cast<uint16_t>(std::stoi(pop3_port_str));
    config.email_address = email_address_edit_->text().toStdString();
    config.username = username_edit_->text().toStdString();
    config.password = password_edit_->text().toStdString();

    // Persist to database
    std::string error;
    if (!email_store_.SaveConfig(config, error)) {
        QMessageBox::critical(this, "Save Failed",
            QString("Failed to save settings:\n%1").arg(QString::fromStdString(error)));
        return;
    }

    accept();
}

void SettingsDialog::onCancel()
{
    reject();
}

// Static: Check SMTP configuration completeness for send operations
std::string SettingsDialog::CheckSmtpConfig(const AccountConfig& config)
{
    std::vector<std::string> missing;

    if (config.smtp_server.empty()) {
        missing.push_back("SMTP server");
    }
    if (config.smtp_port == 0) {
        missing.push_back("SMTP port");
    }
    if (config.email_address.empty()) {
        missing.push_back("Email address");
    }
    if (config.username.empty()) {
        missing.push_back("Username");
    }
    if (config.password.empty()) {
        missing.push_back("Password");
    }

    if (missing.empty()) {
        return "";
    }

    std::string result = "Missing fields: ";
    for (size_t i = 0; i < missing.size(); ++i) {
        if (i > 0) {
            result += ", ";
        }
        result += missing[i];
    }
    return result;
}

// Static: Check POP3 configuration completeness for receive operations
std::string SettingsDialog::CheckPop3Config(const AccountConfig& config)
{
    std::vector<std::string> missing;

    if (config.pop3_server.empty()) {
        missing.push_back("POP3 server");
    }
    if (config.pop3_port == 0) {
        missing.push_back("POP3 port");
    }
    if (config.username.empty()) {
        missing.push_back("Username");
    }
    if (config.password.empty()) {
        missing.push_back("Password");
    }

    if (missing.empty()) {
        return "";
    }

    std::string result = "Missing fields: ";
    for (size_t i = 0; i < missing.size(); ++i) {
        if (i > 0) {
            result += ", ";
        }
        result += missing[i];
    }
    return result;
}
