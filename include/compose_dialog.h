#ifndef COMPOSE_DIALOG_H
#define COMPOSE_DIALOG_H

#include <QDialog>
#include <QLineEdit>
#include <QTextEdit>
#include <QPushButton>
#include <QFormLayout>
#include <QVBoxLayout>
#include <QHBoxLayout>

#include "email_store.h"

class ComposeDialog : public QDialog {
    Q_OBJECT

public:
    explicit ComposeDialog(Email_Store& store, QWidget* parent = nullptr);
    ~ComposeDialog() override = default;

    // Getters for composed email data
    QString getTo() const;
    QString getSubject() const;
    QString getBody() const;

private slots:
    void onSendClicked();
    void onCancelClicked();
    void onBodyTextChanged();

private:
    void SetupUi();

    Email_Store& email_store_;

    QLineEdit* to_edit_;
    QLineEdit* subject_edit_;
    QTextEdit* body_edit_;
    QPushButton* send_button_;
    QPushButton* cancel_button_;

    static constexpr int kMaxBodyLength = 10000;
};

#endif // COMPOSE_DIALOG_H
