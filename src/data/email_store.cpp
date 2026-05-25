#include "email_store.h"
#include <cstring>

Email_Store::Email_Store()
    : db_handle_(nullptr), connected_(false) {
}

Email_Store::~Email_Store() {
    if (connected_) {
        Disconnect();
    }
}

std::string Email_Store::Connect(const std::string& host, const std::string& user,
                                  const std::string& password, const std::string& database,
                                  uint16_t port) {
    // Initialize the MySQL handle
    db_handle_ = mysql_init(nullptr);
    if (!db_handle_) {
        return "mysql_init() failed: unable to allocate connection handle";
    }

    // Attempt to connect to the MySQL server
    MYSQL* result = mysql_real_connect(db_handle_, host.c_str(), user.c_str(),
                                       password.c_str(), database.c_str(),
                                       port, nullptr, 0);
    if (!result) {
        std::string error_msg = mysql_error(db_handle_);
        mysql_close(db_handle_);
        db_handle_ = nullptr;
        return error_msg;
    }

    connected_ = true;
    return "";
}

bool Email_Store::IsConnected() const {
    return connected_;
}

bool Email_Store::StoreEmail(const StoredEmail& email, std::string& out_error) {
    // Check for duplicate UID before inserting
    if (UidExists(email.uid)) {
        out_error = "Duplicate UID";
        return false;
    }

    // Initialize prepared statement
    MYSQL_STMT* stmt = mysql_stmt_init(db_handle_);
    if (!stmt) {
        out_error = "mysql_stmt_init() failed: out of memory";
        return false;
    }

    // Prepare the parameterized INSERT query
    const char* query = "INSERT INTO emails (sender, recipient, subject, body, date, uid) VALUES (?, ?, ?, ?, ?, ?)";
    if (mysql_stmt_prepare(stmt, query, static_cast<unsigned long>(strlen(query)))) {
        out_error = mysql_stmt_error(stmt);
        mysql_stmt_close(stmt);
        return false;
    }

    // Bind parameters
    MYSQL_BIND bind[6];
    memset(bind, 0, sizeof(bind));

    // Parameter 1: sender
    bind[0].buffer_type = MYSQL_TYPE_STRING;
    bind[0].buffer = const_cast<char*>(email.sender.c_str());
    bind[0].buffer_length = static_cast<unsigned long>(email.sender.length());
    unsigned long sender_len = static_cast<unsigned long>(email.sender.length());
    bind[0].length = &sender_len;

    // Parameter 2: recipient
    bind[1].buffer_type = MYSQL_TYPE_STRING;
    bind[1].buffer = const_cast<char*>(email.recipient.c_str());
    bind[1].buffer_length = static_cast<unsigned long>(email.recipient.length());
    unsigned long recipient_len = static_cast<unsigned long>(email.recipient.length());
    bind[1].length = &recipient_len;

    // Parameter 3: subject
    bind[2].buffer_type = MYSQL_TYPE_STRING;
    bind[2].buffer = const_cast<char*>(email.subject.c_str());
    bind[2].buffer_length = static_cast<unsigned long>(email.subject.length());
    unsigned long subject_len = static_cast<unsigned long>(email.subject.length());
    bind[2].length = &subject_len;

    // Parameter 4: body
    bind[3].buffer_type = MYSQL_TYPE_STRING;
    bind[3].buffer = const_cast<char*>(email.body.c_str());
    bind[3].buffer_length = static_cast<unsigned long>(email.body.length());
    unsigned long body_len = static_cast<unsigned long>(email.body.length());
    bind[3].length = &body_len;

    // Parameter 5: date
    bind[4].buffer_type = MYSQL_TYPE_STRING;
    bind[4].buffer = const_cast<char*>(email.date.c_str());
    bind[4].buffer_length = static_cast<unsigned long>(email.date.length());
    unsigned long date_len = static_cast<unsigned long>(email.date.length());
    bind[4].length = &date_len;

    // Parameter 6: uid
    bind[5].buffer_type = MYSQL_TYPE_STRING;
    bind[5].buffer = const_cast<char*>(email.uid.c_str());
    bind[5].buffer_length = static_cast<unsigned long>(email.uid.length());
    unsigned long uid_len = static_cast<unsigned long>(email.uid.length());
    bind[5].length = &uid_len;

    if (mysql_stmt_bind_param(stmt, bind)) {
        out_error = mysql_stmt_error(stmt);
        mysql_stmt_close(stmt);
        return false;
    }

    // Execute the prepared statement
    if (mysql_stmt_execute(stmt)) {
        out_error = mysql_stmt_error(stmt);
        mysql_stmt_close(stmt);
        return false;
    }

    // Clean up
    mysql_stmt_close(stmt);
    return true;
}

std::vector<StoredEmail> Email_Store::LoadAllEmails(std::string& out_error) {
    std::vector<StoredEmail> emails;

    const char* query = "SELECT id, sender, recipient, subject, body, date, uid FROM emails ORDER BY date DESC";
    if (mysql_query(db_handle_, query)) {
        out_error = mysql_error(db_handle_);
        return emails;
    }

    MYSQL_RES* result = mysql_store_result(db_handle_);
    if (!result) {
        out_error = mysql_error(db_handle_);
        return emails;
    }

    MYSQL_ROW row;
    while ((row = mysql_fetch_row(result)) != nullptr) {
        StoredEmail email;
        email.id        = row[0] ? std::stoi(row[0]) : 0;
        email.sender    = row[1] ? row[1] : "";
        email.recipient = row[2] ? row[2] : "";
        email.subject   = row[3] ? row[3] : "";
        email.body      = row[4] ? row[4] : "";
        email.date      = row[5] ? row[5] : "";
        email.uid       = row[6] ? row[6] : "";
        emails.push_back(email);
    }

    mysql_free_result(result);
    return emails;
}

bool Email_Store::DeleteEmail(const std::string& uid, std::string& out_error) {
    // Initialize prepared statement
    MYSQL_STMT* stmt = mysql_stmt_init(db_handle_);
    if (!stmt) {
        out_error = "mysql_stmt_init() failed: out of memory";
        return false;
    }

    // Prepare the parameterized DELETE query
    const char* query = "DELETE FROM emails WHERE uid = ?";
    if (mysql_stmt_prepare(stmt, query, static_cast<unsigned long>(strlen(query)))) {
        out_error = mysql_stmt_error(stmt);
        mysql_stmt_close(stmt);
        return false;
    }

    // Bind the uid parameter
    MYSQL_BIND bind[1];
    memset(bind, 0, sizeof(bind));

    bind[0].buffer_type = MYSQL_TYPE_STRING;
    bind[0].buffer = const_cast<char*>(uid.c_str());
    bind[0].buffer_length = static_cast<unsigned long>(uid.length());
    unsigned long uid_len = static_cast<unsigned long>(uid.length());
    bind[0].length = &uid_len;

    if (mysql_stmt_bind_param(stmt, bind)) {
        out_error = mysql_stmt_error(stmt);
        mysql_stmt_close(stmt);
        return false;
    }

    // Execute the prepared statement
    if (mysql_stmt_execute(stmt)) {
        out_error = mysql_stmt_error(stmt);
        mysql_stmt_close(stmt);
        return false;
    }

    // Clean up
    mysql_stmt_close(stmt);
    return true;
}

bool Email_Store::UidExists(const std::string& uid) {
    if (!connected_ || !db_handle_) {
        return false;
    }

    // Initialize prepared statement
    MYSQL_STMT* stmt = mysql_stmt_init(db_handle_);
    if (!stmt) {
        return false;
    }

    // Prepare the parameterized SELECT COUNT(*) query
    const char* query = "SELECT COUNT(*) FROM emails WHERE uid = ?";
    if (mysql_stmt_prepare(stmt, query, static_cast<unsigned long>(strlen(query)))) {
        mysql_stmt_close(stmt);
        return false;
    }

    // Bind the uid parameter
    MYSQL_BIND param_bind;
    memset(&param_bind, 0, sizeof(param_bind));
    param_bind.buffer_type = MYSQL_TYPE_STRING;
    param_bind.buffer = const_cast<char*>(uid.c_str());
    param_bind.buffer_length = static_cast<unsigned long>(uid.length());
    unsigned long uid_len = static_cast<unsigned long>(uid.length());
    param_bind.length = &uid_len;

    if (mysql_stmt_bind_param(stmt, &param_bind)) {
        mysql_stmt_close(stmt);
        return false;
    }

    // Execute the prepared statement
    if (mysql_stmt_execute(stmt)) {
        mysql_stmt_close(stmt);
        return false;
    }

    // Bind the result (count)
    long count = 0;
    MYSQL_BIND result_bind;
    memset(&result_bind, 0, sizeof(result_bind));
    result_bind.buffer_type = MYSQL_TYPE_LONG;
    result_bind.buffer = &count;

    if (mysql_stmt_bind_result(stmt, &result_bind)) {
        mysql_stmt_close(stmt);
        return false;
    }

    // Fetch the result
    if (mysql_stmt_fetch(stmt)) {
        mysql_stmt_close(stmt);
        return false;
    }

    // Clean up
    mysql_stmt_close(stmt);

    return count > 0;
}

bool Email_Store::SaveConfig(const AccountConfig& config, std::string& out_error) {
    // Initialize prepared statement
    MYSQL_STMT* stmt = mysql_stmt_init(db_handle_);
    if (!stmt) {
        out_error = "mysql_stmt_init() failed: out of memory";
        return false;
    }

    // Prepare the parameterized INSERT ON DUPLICATE KEY UPDATE query
    const char* query =
        "INSERT INTO account_config (id, smtp_server, smtp_port, pop3_server, pop3_port, "
        "email_address, username, password) VALUES (1, ?, ?, ?, ?, ?, ?, ?) "
        "ON DUPLICATE KEY UPDATE smtp_server=VALUES(smtp_server), smtp_port=VALUES(smtp_port), "
        "pop3_server=VALUES(pop3_server), pop3_port=VALUES(pop3_port), "
        "email_address=VALUES(email_address), username=VALUES(username), password=VALUES(password)";

    if (mysql_stmt_prepare(stmt, query, static_cast<unsigned long>(strlen(query)))) {
        out_error = mysql_stmt_error(stmt);
        mysql_stmt_close(stmt);
        return false;
    }

    // Bind parameters
    MYSQL_BIND bind[7];
    memset(bind, 0, sizeof(bind));

    // Parameter 1: smtp_server (string)
    bind[0].buffer_type = MYSQL_TYPE_STRING;
    bind[0].buffer = const_cast<char*>(config.smtp_server.c_str());
    bind[0].buffer_length = static_cast<unsigned long>(config.smtp_server.length());
    unsigned long smtp_server_len = static_cast<unsigned long>(config.smtp_server.length());
    bind[0].length = &smtp_server_len;

    // Parameter 2: smtp_port (integer)
    int smtp_port_val = static_cast<int>(config.smtp_port);
    bind[1].buffer_type = MYSQL_TYPE_LONG;
    bind[1].buffer = &smtp_port_val;

    // Parameter 3: pop3_server (string)
    bind[2].buffer_type = MYSQL_TYPE_STRING;
    bind[2].buffer = const_cast<char*>(config.pop3_server.c_str());
    bind[2].buffer_length = static_cast<unsigned long>(config.pop3_server.length());
    unsigned long pop3_server_len = static_cast<unsigned long>(config.pop3_server.length());
    bind[2].length = &pop3_server_len;

    // Parameter 4: pop3_port (integer)
    int pop3_port_val = static_cast<int>(config.pop3_port);
    bind[3].buffer_type = MYSQL_TYPE_LONG;
    bind[3].buffer = &pop3_port_val;

    // Parameter 5: email_address (string)
    bind[4].buffer_type = MYSQL_TYPE_STRING;
    bind[4].buffer = const_cast<char*>(config.email_address.c_str());
    bind[4].buffer_length = static_cast<unsigned long>(config.email_address.length());
    unsigned long email_len = static_cast<unsigned long>(config.email_address.length());
    bind[4].length = &email_len;

    // Parameter 6: username (string)
    bind[5].buffer_type = MYSQL_TYPE_STRING;
    bind[5].buffer = const_cast<char*>(config.username.c_str());
    bind[5].buffer_length = static_cast<unsigned long>(config.username.length());
    unsigned long username_len = static_cast<unsigned long>(config.username.length());
    bind[5].length = &username_len;

    // Parameter 7: password (string)
    bind[6].buffer_type = MYSQL_TYPE_STRING;
    bind[6].buffer = const_cast<char*>(config.password.c_str());
    bind[6].buffer_length = static_cast<unsigned long>(config.password.length());
    unsigned long password_len = static_cast<unsigned long>(config.password.length());
    bind[6].length = &password_len;

    if (mysql_stmt_bind_param(stmt, bind)) {
        out_error = mysql_stmt_error(stmt);
        mysql_stmt_close(stmt);
        return false;
    }

    // Execute the prepared statement
    if (mysql_stmt_execute(stmt)) {
        out_error = mysql_stmt_error(stmt);
        mysql_stmt_close(stmt);
        return false;
    }

    // Clean up
    mysql_stmt_close(stmt);
    return true;
}

AccountConfig Email_Store::LoadConfig(std::string& out_error) {
    AccountConfig config{};

    const char* query = "SELECT smtp_server, smtp_port, pop3_server, pop3_port, "
                        "email_address, username, password FROM account_config WHERE id = 1";

    if (mysql_query(db_handle_, query)) {
        out_error = mysql_error(db_handle_);
        return config;
    }

    MYSQL_RES* result = mysql_store_result(db_handle_);
    if (!result) {
        out_error = mysql_error(db_handle_);
        return config;
    }

    MYSQL_ROW row = mysql_fetch_row(result);
    if (row) {
        config.smtp_server  = row[0] ? row[0] : "";
        config.smtp_port    = row[1] ? static_cast<uint16_t>(std::stoi(row[1])) : 0;
        config.pop3_server  = row[2] ? row[2] : "";
        config.pop3_port    = row[3] ? static_cast<uint16_t>(std::stoi(row[3])) : 0;
        config.email_address = row[4] ? row[4] : "";
        config.username     = row[5] ? row[5] : "";
        config.password     = row[6] ? row[6] : "";
    }
    // If no row exists, config remains default-initialized (empty strings, 0 ports)

    mysql_free_result(result);
    return config;
}

void Email_Store::Disconnect() {
    if (db_handle_) {
        mysql_close(db_handle_);
        db_handle_ = nullptr;
    }
    connected_ = false;
}
