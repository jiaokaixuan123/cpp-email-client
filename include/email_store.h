#ifndef EMAIL_STORE_H
#define EMAIL_STORE_H

#include <mysql.h>
#include <string>
#include <vector>
#include <cstdint>

struct StoredEmail {
    int id;
    std::string sender;
    std::string recipient;
    std::string subject;
    std::string body;
    std::string date;
    std::string uid;  // POP3 UIDL unique identifier
};

struct AccountConfig {
    std::string smtp_server;
    uint16_t smtp_port;
    std::string pop3_server;
    uint16_t pop3_port;
    std::string email_address;
    std::string username;
    std::string password;
};

class Email_Store {
public:
    Email_Store();
    ~Email_Store();

    // Connect to database. Returns error string on failure, empty on success.
    std::string Connect(const std::string& host, const std::string& user = "root",
                        const std::string& password = "", const std::string& database = "email_system",
                        uint16_t port = 3306);

    // Check if database is connected.
    bool IsConnected() const;

    // Store an email. Returns false if duplicate UID exists.
    bool StoreEmail(const StoredEmail& email, std::string& out_error);

    // Load all emails ordered by date descending.
    std::vector<StoredEmail> LoadAllEmails(std::string& out_error);

    // Delete an email by UID.
    bool DeleteEmail(const std::string& uid, std::string& out_error);

    // Check if a UID already exists (duplicate detection).
    bool UidExists(const std::string& uid);

    // Save account configuration.
    bool SaveConfig(const AccountConfig& config, std::string& out_error);

    // Load account configuration.
    AccountConfig LoadConfig(std::string& out_error);

    // Disconnect from database.
    void Disconnect();

private:
    MYSQL* db_handle_;
    bool connected_;
};

#endif // EMAIL_STORE_H
