#ifndef MAIN_WINDOW_H
#define MAIN_WINDOW_H

#include <QMainWindow>
#include <QListWidget>
#include <QTextEdit>
#include <QSplitter>
#include <QToolBar>
#include <QStatusBar>
#include <QPushButton>
#include <QAction>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QCloseEvent>
#include <QThread>

#include "email_store.h"

#include <vector>

class NetworkWorker;

class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(Email_Store& store, QWidget* parent = nullptr);
    ~MainWindow() override;

    // Refresh the email list from the store
    void RefreshEmailList();

    // Update the status bar message
    void UpdateStatus(const QString& status);

protected:
    void closeEvent(QCloseEvent* event) override;

public slots:
    void onCompose();
    void onReceive();
    void onDelete();
    void onSettings();
    void onEmailSelected(QListWidgetItem* current, QListWidgetItem* previous);

private slots:
    void onOperationComplete(bool success, const QString& message);

private:
    void SetupUi();
    void SetupToolbar();
    void SetupWorkerThread();
    void PopulateEmailList();
    void DisplayEmail(const StoredEmail& email);
    void SetNetworkActionsEnabled(bool enabled);

    Email_Store& email_store_;
    QListWidget* email_list_widget_;
    QTextEdit* email_content_widget_;
    QStatusBar* status_bar_;
    QSplitter* splitter_;

    QAction* compose_action_;
    QAction* receive_action_;
    QAction* delete_action_;
    QAction* settings_action_;

    std::vector<StoredEmail> emails_;

    // Threading members
    QThread* worker_thread_;
    NetworkWorker* network_worker_;
};

#endif // MAIN_WINDOW_H
