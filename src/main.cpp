#include "socket_manager.h"
#include "email_store.h"
#include "main_window.h"

#include <QApplication>
#include <QMessageBox>

#include <string>

int main(int argc, char* argv[])
{
    // Initialize Winsock 2.2
    std::string winsock_error = Socket_Manager::Initialize();
    if (!winsock_error.empty()) {
        // Need QApplication to show a message box
        QApplication app(argc, argv);
        QMessageBox::critical(nullptr, "Initialization Error",
            QString("Failed to initialize Winsock:\n%1").arg(
                QString::fromStdString(winsock_error)));
        return 1;
    }

    // Create Qt application instance
    QApplication app(argc, argv);

    // Connect to MySQL database
    Email_Store email_store;
    std::string db_error = email_store.Connect("localhost");
    if (!db_error.empty()) {
        QMessageBox::critical(nullptr, "Database Error",
            QString("Failed to connect to MySQL database:\n%1").arg(
                QString::fromStdString(db_error)));
        Socket_Manager::Cleanup();
        return 1;
    }

    // Create and show the main window
    MainWindow main_window(email_store);
    main_window.show();

    // Run the Qt event loop
    int result = app.exec();

    // Cleanup resources
    email_store.Disconnect();
    Socket_Manager::Cleanup();

    return result;
}
