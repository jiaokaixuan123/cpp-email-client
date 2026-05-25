#include "compose_dialog.h"
#include "validator.h"

#include <QMessageBox>
#include <QLabel>

ComposeDialog::ComposeDialog(Email_Store& store, QWidget* parent)
    : QDialog(parent)
    , email_store_(store)
    , to_edit_(nullptr)
    , subject_edit_(nullptr)
    , body_edit_(nullptr)
    , send_button_(nullptr)
    , cancel_button_(nullptr)
{
    SetupUi();
}

void ComposeDialog::SetupUi()
{
    setWindowTitle("Compose Email");
    resize(500, 400);

    // Main layout
    QVBoxLayout* main_layout = new QVBoxLayout(this);

    // Form layout for To and Subject fields
    QFormLayout* form_layout = new QFormLayout();

    to_edit_ = new QLineEdit(this);
    to_edit_->setMaxLength(320);
    to_edit_->setPlaceholderText("recipient@example.com");
    form_layout->addRow("To:", to_edit_);

    subject_edit_ = new QLineEdit(this);
    subject_edit_->setMaxLength(255);
    subject_edit_->setPlaceholderText("Subject");
    form_layout->addRow("Subject:", subject_edit_);

    main_layout->addLayout(form_layout);

    // Body text edit
    QLabel* body_label = new QLabel("Body:", this);
    main_layout->addWidget(body_label);

    body_edit_ = new QTextEdit(this);
    body_edit_->setPlaceholderText("Type your message here...");
    main_layout->addWidget(body_edit_);

    // Connect body text change to enforce length limit
    connect(body_edit_, &QTextEdit::textChanged,
            this, &ComposeDialog::onBodyTextChanged);

    // Button layout
    QHBoxLayout* button_layout = new QHBoxLayout();
    button_layout->addStretch();

    send_button_ = new QPushButton("Send", this);
    cancel_button_ = new QPushButton("Cancel", this);

    button_layout->addWidget(send_button_);
    button_layout->addWidget(cancel_button_);

    main_layout->addLayout(button_layout);

    // Connect buttons
    connect(send_button_, &QPushButton::clicked,
            this, &ComposeDialog::onSendClicked);
    connect(cancel_button_, &QPushButton::clicked,
            this, &ComposeDialog::onCancelClicked);
}

void ComposeDialog::onSendClicked()
{
    // Validate To field
    QString to_text = to_edit_->text().trimmed();

    if (to_text.isEmpty()) {
        QMessageBox::warning(this, "Validation Error",
                             "Recipient address is required");
        return;
    }

    if (!Validator::IsValidEmail(to_text.toStdString())) {
        QMessageBox::warning(this, "Validation Error",
                             "Invalid email address format");
        return;
    }

    // Validation passed, accept the dialog
    accept();
}

void ComposeDialog::onCancelClicked()
{
    reject();
}

void ComposeDialog::onBodyTextChanged()
{
    // Enforce body length limit
    QString text = body_edit_->toPlainText();
    if (text.length() > kMaxBodyLength) {
        // Truncate to max length
        body_edit_->blockSignals(true);
        QTextCursor cursor = body_edit_->textCursor();
        int pos = cursor.position();

        body_edit_->setPlainText(text.left(kMaxBodyLength));

        // Restore cursor position (clamped to new length)
        cursor.setPosition(qMin(pos, kMaxBodyLength));
        body_edit_->setTextCursor(cursor);
        body_edit_->blockSignals(false);
    }
}

QString ComposeDialog::getTo() const
{
    return to_edit_->text().trimmed();
}

QString ComposeDialog::getSubject() const
{
    return subject_edit_->text().trimmed();
}

QString ComposeDialog::getBody() const
{
    return body_edit_->toPlainText();
}
