#ifndef SETTINGS_DIALOG_H
#define SETTINGS_DIALOG_H

#include <QDialog>
#include <QLineEdit>
#include <QFormLayout>
#include <QPushButton>
#include <QString>

#include "email_store.h"

#include <string>
#include <vector>

class SettingsDialog : public QDialog {
    Q_OBJECT

public:
    explicit SettingsDialog(Email_Store& store, QWidget* parent = nullptr);
    ~SettingsDialog() override = default;

    // Pre-operation configuration checks.
    // Returns empty string if all required fields are present,
    // or "Missing fields: X, Y, Z" if any are missing.
    static std::string CheckSmtpConfig(const AccountConfig& config);
    static std::string CheckPop3Config(const AccountConfig& config);

private slots:
    void onSave();
    void onCancel();

private:
    void SetupUi();
    void LoadSettings();

    Email_Store& email_store_;

    QLineEdit* smtp_server_edit_;
    QLineEdit* smtp_port_edit_;
    QLineEdit* pop3_server_edit_;
    QLineEdit* pop3_port_edit_;
    QLineEdit* email_address_edit_;
    QLineEdit* username_edit_;
    QLineEdit* password_edit_;

    QPushButton* save_button_;
    QPushButton* cancel_button_;
};

#endif // SETTINGS_DIALOG_H
