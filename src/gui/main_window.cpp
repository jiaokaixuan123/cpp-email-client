#include "main_window.h"
#include "compose_dialog.h"
#include "email_parser.h"
#include "network_worker.h"
#include "pop3_client.h"
#include "settings_dialog.h"
#include "smtp_client.h"
#include "socket_manager.h"
#include "validator.h"

#include <QMessageBox>
#include <QFont>
#include <QIcon>
#include <QStringList>
#include <QThread>

MainWindow::MainWindow(Email_Store& store, QWidget* parent)
    : QMainWindow(parent)
    , email_store_(store)
    , email_list_widget_(nullptr)
    , email_content_widget_(nullptr)
    , status_bar_(nullptr)
    , splitter_(nullptr)
    , compose_action_(nullptr)
    , receive_action_(nullptr)
    , delete_action_(nullptr)
    , settings_action_(nullptr)
    , worker_thread_(nullptr)
    , network_worker_(nullptr)
{
    SetupUi();
    SetupToolbar();
    SetupWorkerThread();

    // Load emails at startup
    std::string error;
    emails_ = email_store_.LoadAllEmails(error);

    if (!error.empty()) {
        QMessageBox::critical(this, "Database Error",
            QString("Failed to load emails:\n%1").arg(QString::fromStdString(error)));
    }

    PopulateEmailList();
    UpdateStatus("Ready");
}

MainWindow::~MainWindow()
{
    if (worker_thread_ && worker_thread_->isRunning()) {
        worker_thread_->quit();
        worker_thread_->wait();
    }
}

void MainWindow::closeEvent(QCloseEvent* event)
{
    if (worker_thread_ && worker_thread_->isRunning()) {
        worker_thread_->quit();
        worker_thread_->wait();
    }
    event->accept();
}

void MainWindow::SetupWorkerThread()
{
    worker_thread_ = new QThread(this);
    network_worker_ = new NetworkWorker();
    network_worker_->moveToThread(worker_thread_);

    // Connect worker signals to MainWindow slots
    connect(network_worker_, &NetworkWorker::operationComplete,
            this, &MainWindow::onOperationComplete);
    connect(network_worker_, &NetworkWorker::progressUpdate,
            this, &MainWindow::UpdateStatus);

    // Clean up worker when thread finishes
    connect(worker_thread_, &QThread::finished,
            network_worker_, &QObject::deleteLater);

    worker_thread_->start();
}

void MainWindow::SetNetworkActionsEnabled(bool enabled)
{
    compose_action_->setEnabled(enabled);
    receive_action_->setEnabled(enabled);
    delete_action_->setEnabled(enabled);
}

void MainWindow::onOperationComplete(bool success, const QString& message)
{
    SetNetworkActionsEnabled(true);
    UpdateStatus(message);

    // Refresh the email list after receive or delete operations
    if (success) {
        RefreshEmailList();
    }
}

void MainWindow::SetupUi()
{
    setWindowTitle("Email System");
    resize(900, 600);

    // Create the splitter for left/right panels
    splitter_ = new QSplitter(Qt::Horizontal, this);

    // Left panel: email list
    email_list_widget_ = new QListWidget(splitter_);
    email_list_widget_->setMinimumWidth(280);

    // Right panel: email content (read-only)
    email_content_widget_ = new QTextEdit(splitter_);
    email_content_widget_->setReadOnly(true);
    email_content_widget_->setMinimumWidth(400);

    splitter_->addWidget(email_list_widget_);
    splitter_->addWidget(email_content_widget_);
    splitter_->setStretchFactor(0, 1);
    splitter_->setStretchFactor(1, 2);

    setCentralWidget(splitter_);

    // Status bar
    status_bar_ = statusBar();

    // Connect selection signal
    connect(email_list_widget_, &QListWidget::currentItemChanged,
            this, &MainWindow::onEmailSelected);
}

void MainWindow::SetupToolbar()
{
    QToolBar* toolbar = addToolBar("Main Toolbar");
    toolbar->setMovable(false);

    compose_action_ = toolbar->addAction("Compose");
    receive_action_ = toolbar->addAction("Receive");
    delete_action_ = toolbar->addAction("Delete");
    toolbar->addSeparator();
    settings_action_ = toolbar->addAction("Settings");

    connect(compose_action_, &QAction::triggered, this, &MainWindow::onCompose);
    connect(receive_action_, &QAction::triggered, this, &MainWindow::onReceive);
    connect(delete_action_, &QAction::triggered, this, &MainWindow::onDelete);
    connect(settings_action_, &QAction::triggered, this, &MainWindow::onSettings);
}

void MainWindow::PopulateEmailList()
{
    email_list_widget_->clear();

    for (const auto& email : emails_) {
        // Format: "From: sender\nSubject: subject\nDate: date"
        QString item_text = QString("From: %1\nSubject: %2\nDate: %3")
            .arg(QString::fromStdString(email.sender))
            .arg(QString::fromStdString(email.subject))
            .arg(QString::fromStdString(email.date));

        QListWidgetItem* item = new QListWidgetItem(item_text, email_list_widget_);
        item->setData(Qt::UserRole, email_list_widget_->count() - 1);
    }
}

void MainWindow::DisplayEmail(const StoredEmail& email)
{
    // Check if raw_content display is needed (parse_error scenario)
    // StoredEmail doesn't carry parse_error flag directly, but if subject/sender
    // are empty or body is empty while we have data, we display normally.
    // For parse_error display, we rely on the body containing raw content.

    QString html;
    html += "<div style='font-family: sans-serif;'>";
    html += "<p><b>From:</b> " + QString::fromStdString(email.sender).toHtmlEscaped() + "</p>";
    html += "<p><b>To:</b> " + QString::fromStdString(email.recipient).toHtmlEscaped() + "</p>";
    html += "<p><b>Subject:</b> " + QString::fromStdString(email.subject).toHtmlEscaped() + "</p>";
    html += "<p><b>Date:</b> " + QString::fromStdString(email.date).toHtmlEscaped() + "</p>";
    html += "<hr>";
    html += "<pre>" + QString::fromStdString(email.body).toHtmlEscaped() + "</pre>";
    html += "</div>";

    email_content_widget_->setHtml(html);
}

void MainWindow::RefreshEmailList()
{
    std::string error;
    emails_ = email_store_.LoadAllEmails(error);

    if (!error.empty()) {
        UpdateStatus("Error: " + QString::fromStdString(error));
        return;
    }

    PopulateEmailList();
}

void MainWindow::UpdateStatus(const QString& status)
{
    status_bar_->showMessage(status);
}

void MainWindow::onCompose()
{
    ComposeDialog dialog(email_store_, this);
    if (dialog.exec() == QDialog::Accepted) {
        // Get composed email data
        std::string to = dialog.getTo().toStdString();
        std::string subject = dialog.getSubject().toStdString();
        std::string body = dialog.getBody().toStdString();

        // Load account config
        std::string config_error;
        AccountConfig config = email_store_.LoadConfig(config_error);

        if (!config_error.empty()) {
            UpdateStatus("Error: " + QString::fromStdString(config_error));
            return;
        }

        if (config.smtp_server.empty() || config.smtp_port == 0) {
            QMessageBox::warning(this, "Configuration Error",
                "SMTP server settings are not configured.\nPlease configure them in Settings.");
            return;
        }

        SetNetworkActionsEnabled(false);
        UpdateStatus("Sending...");

        // Invoke doSend on the worker thread
        QMetaObject::invokeMethod(network_worker_, [=]() {
            network_worker_->doSend(
                config.smtp_server, config.smtp_port,
                config.username, config.password,
                config.email_address, to,
                subject, body);
        }, Qt::QueuedConnection);
    }
}

void MainWindow::onReceive()
{
    UpdateStatus("Receiving...");

    // Load config and validate POP3 settings
    std::string config_error;
    AccountConfig config = email_store_.LoadConfig(config_error);

    if (!config_error.empty()) {
        UpdateStatus("Receive failed: " + QString::fromStdString(config_error));
        return;
    }

    // Check POP3 configuration is complete
    QStringList missing_fields;
    if (config.pop3_server.empty()) missing_fields << "POP3 Server";
    if (config.pop3_port == 0) missing_fields << "POP3 Port";
    if (config.username.empty()) missing_fields << "Username";
    if (config.password.empty()) missing_fields << "Password";

    if (!missing_fields.isEmpty()) {
        QMessageBox::warning(this, "Configuration Incomplete",
            "POP3 configuration is incomplete. Missing fields:\n- " +
            missing_fields.join("\n- "));
        UpdateStatus("Receive failed: configuration incomplete");
        return;
    }

    SetNetworkActionsEnabled(false);

    // Invoke doReceive on the worker thread
    QMetaObject::invokeMethod(network_worker_, [=]() {
        network_worker_->doReceive(
            config.pop3_server, config.pop3_port,
            config.username, config.password,
            &email_store_);
    }, Qt::QueuedConnection);
}

void MainWindow::onDelete()
{
    // Verify an email is selected
    if (!email_list_widget_->currentItem()) {
        QMessageBox::warning(this, "No Selection", "No email selected");
        return;
    }

    // Get selected email's UID from emails_ vector
    int index = email_list_widget_->currentItem()->data(Qt::UserRole).toInt();
    if (index < 0 || index >= static_cast<int>(emails_.size())) {
        QMessageBox::warning(this, "Error", "Invalid email selection");
        return;
    }

    std::string uid = emails_[index].uid;

    // Load config to get POP3 settings
    std::string config_error;
    AccountConfig config = email_store_.LoadConfig(config_error);

    if (!config_error.empty()) {
        UpdateStatus("Delete failed: " + QString::fromStdString(config_error));
        return;
    }

    // Check POP3 config is complete
    if (config.pop3_server.empty() || config.pop3_port == 0 ||
        config.username.empty() || config.password.empty()) {
        UpdateStatus("Delete failed: POP3 configuration incomplete");
        return;
    }

    SetNetworkActionsEnabled(false);
    UpdateStatus("Deleting...");

    // Invoke doDelete on the worker thread
    QMetaObject::invokeMethod(network_worker_, [=]() {
        network_worker_->doDelete(
            config.pop3_server, config.pop3_port,
            config.username, config.password,
            uid, &email_store_);
    }, Qt::QueuedConnection);
}

void MainWindow::onSettings()
{
    SettingsDialog dialog(email_store_, this);
    dialog.exec();
}

void MainWindow::onEmailSelected(QListWidgetItem* current, QListWidgetItem* /*previous*/)
{
    if (!current) {
        email_content_widget_->clear();
        return;
    }

    int index = current->data(Qt::UserRole).toInt();
    if (index >= 0 && index < static_cast<int>(emails_.size())) {
        DisplayEmail(emails_[index]);
    }
}
