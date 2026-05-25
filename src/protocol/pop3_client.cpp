#include "pop3_client.h"

POP3_Client::POP3_Client(Socket_Manager& socket_mgr)
    : socket_mgr_(socket_mgr) {
}

Pop3Result POP3_Client::Connect(const std::string& server, uint16_t port,
                                 const std::string& username, const std::string& password,
                                 SOCKET& out_socket) {
    out_socket = INVALID_SOCKET;

    // Step 1: Connect to POP3 server with 10-second timeout
    std::string error;
    SOCKET sock = socket_mgr_.Connect(server, port, 10, error);
    if (sock == INVALID_SOCKET) {
        return {false, "Failed to connect to POP3 server " + server + ":" +
                       std::to_string(port) + " - " + error};
    }

    // Step 2: Wait for +OK greeting with 10-second timeout
    std::string greeting = socket_mgr_.ReceiveLine(sock, 10, error);
    if (greeting.empty()) {
        socket_mgr_.Close(sock);
        return {false, "Failed to receive POP3 greeting from " + server + " - " + error};
    }

    if (!IsOk(greeting)) {
        socket_mgr_.Close(sock);
        return {false, "POP3 server rejected connection: " + ExtractErrorText(greeting)};
    }

    // Step 3: Send USER command
    std::string user_cmd = "USER " + username + "\r\n";
    int sent = socket_mgr_.Send(sock, user_cmd, 10, error);
    if (sent < 0) {
        socket_mgr_.Close(sock);
        return {false, "Failed to send USER command - " + error};
    }

    // Wait for USER response
    std::string user_response = socket_mgr_.ReceiveLine(sock, 10, error);
    if (user_response.empty()) {
        socket_mgr_.Close(sock);
        return {false, "Failed to receive USER response - " + error};
    }

    if (!IsOk(user_response)) {
        socket_mgr_.Close(sock);
        return {false, "USER command failed: " + ExtractErrorText(user_response)};
    }

    // Step 4: Send PASS command
    std::string pass_cmd = "PASS " + password + "\r\n";
    sent = socket_mgr_.Send(sock, pass_cmd, 10, error);
    if (sent < 0) {
        socket_mgr_.Close(sock);
        return {false, "Failed to send PASS command - " + error};
    }

    // Wait for PASS response
    std::string pass_response = socket_mgr_.ReceiveLine(sock, 10, error);
    if (pass_response.empty()) {
        socket_mgr_.Close(sock);
        return {false, "Failed to receive PASS response - " + error};
    }

    if (!IsOk(pass_response)) {
        socket_mgr_.Close(sock);
        return {false, "Authentication failed: " + ExtractErrorText(pass_response)};
    }

    // Success - return the authenticated socket
    out_socket = sock;
    return {true, ""};
}

Pop3Result POP3_Client::Stat(SOCKET sock, MailboxStat& out_stat) {
    out_stat = {0, 0};
    std::string error;

    // Send STAT command
    std::string cmd = "STAT\r\n";
    int sent = socket_mgr_.Send(sock, cmd, 30, error);
    if (sent < 0) {
        return {false, "Failed to send STAT command - " + error};
    }

    // Receive response
    std::string response = socket_mgr_.ReceiveLine(sock, 30, error);
    if (response.empty()) {
        return {false, "Failed to receive STAT response - " + error};
    }

    // Check +OK
    if (!IsOk(response)) {
        return {false, "STAT failed: " + ExtractErrorText(response)};
    }

    // Parse "+OK count size\r\n"
    // Find the space after "+OK"
    size_t first_space = response.find(' ');
    if (first_space == std::string::npos) {
        return {false, "STAT response malformed: " + response};
    }
    size_t second_space = response.find(' ', first_space + 1);
    if (second_space == std::string::npos) {
        return {false, "STAT response malformed: " + response};
    }

    std::string count_str = response.substr(first_space + 1, second_space - first_space - 1);
    std::string size_str = response.substr(second_space + 1);

    // Strip trailing CRLF from size_str
    while (!size_str.empty() && (size_str.back() == '\r' || size_str.back() == '\n')) {
        size_str.pop_back();
    }

    out_stat.message_count = std::stoi(count_str);
    out_stat.total_size = std::stoi(size_str);

    return {true, ""};
}

Pop3Result POP3_Client::List(SOCKET sock, std::vector<MessageInfo>& out_list) {
    out_list.clear();
    std::string error;

    // Send LIST command
    std::string cmd = "LIST\r\n";
    int sent = socket_mgr_.Send(sock, cmd, 30, error);
    if (sent < 0) {
        return {false, "Failed to send LIST command - " + error};
    }

    // Receive first line response
    std::string response = socket_mgr_.ReceiveLine(sock, 30, error);
    if (response.empty()) {
        return {false, "Failed to receive LIST response - " + error};
    }

    if (!IsOk(response)) {
        return {false, "LIST failed: " + ExtractErrorText(response)};
    }

    // Read multi-line response
    std::string multi_error;
    std::string content = ReadMultiLine(sock, multi_error);
    if (!multi_error.empty()) {
        return {false, "Failed to read LIST data - " + multi_error};
    }

    // Parse each line: "number size"
    size_t pos = 0;
    while (pos < content.size()) {
        size_t line_end = content.find('\n', pos);
        std::string line;
        if (line_end == std::string::npos) {
            line = content.substr(pos);
            pos = content.size();
        } else {
            line = content.substr(pos, line_end - pos);
            pos = line_end + 1;
        }

        // Strip trailing CR
        while (!line.empty() && (line.back() == '\r' || line.back() == '\n')) {
            line.pop_back();
        }

        if (line.empty()) continue;

        // Parse "number size"
        size_t space = line.find(' ');
        if (space != std::string::npos) {
            MessageInfo info;
            info.number = std::stoi(line.substr(0, space));
            info.size = std::stoi(line.substr(space + 1));
            out_list.push_back(info);
        }
    }

    return {true, ""};
}

Pop3Result POP3_Client::Retrieve(SOCKET sock, int msg_number, std::string& out_content) {
    out_content.clear();
    std::string error;

    // Send RETR command
    std::string cmd = "RETR " + std::to_string(msg_number) + "\r\n";
    int sent = socket_mgr_.Send(sock, cmd, 30, error);
    if (sent < 0) {
        return {false, "Failed to send RETR command - " + error};
    }

    // Receive first line response
    std::string response = socket_mgr_.ReceiveLine(sock, 30, error);
    if (response.empty()) {
        return {false, "Failed to receive RETR response - " + error};
    }

    if (!IsOk(response)) {
        return {false, "RETR failed: " + ExtractErrorText(response)};
    }

    // Read multi-line message content
    std::string multi_error;
    out_content = ReadMultiLine(sock, multi_error);
    if (!multi_error.empty()) {
        return {false, "Failed to read message content - " + multi_error};
    }

    return {true, ""};
}

Pop3Result POP3_Client::GetUidl(SOCKET sock, int msg_number, std::string& out_uid) {
    out_uid.clear();
    std::string error;

    // Send UIDL command
    std::string cmd = "UIDL " + std::to_string(msg_number) + "\r\n";
    int sent = socket_mgr_.Send(sock, cmd, 30, error);
    if (sent < 0) {
        return {false, "Failed to send UIDL command - " + error};
    }

    // Receive response
    std::string response = socket_mgr_.ReceiveLine(sock, 30, error);
    if (response.empty()) {
        return {false, "Failed to receive UIDL response - " + error};
    }

    if (!IsOk(response)) {
        return {false, "UIDL failed: " + ExtractErrorText(response)};
    }

    // Parse "+OK number uid\r\n"
    // Find the second space (after "+OK number")
    size_t first_space = response.find(' ');
    if (first_space == std::string::npos) {
        return {false, "UIDL response malformed: " + response};
    }
    size_t second_space = response.find(' ', first_space + 1);
    if (second_space == std::string::npos) {
        return {false, "UIDL response malformed: " + response};
    }

    std::string uid = response.substr(second_space + 1);

    // Strip trailing CRLF
    while (!uid.empty() && (uid.back() == '\r' || uid.back() == '\n')) {
        uid.pop_back();
    }

    out_uid = uid;
    return {true, ""};
}

Pop3Result POP3_Client::Delete(SOCKET sock, int msg_number) {
    std::string error;

    // Send DELE command
    std::string cmd = "DELE " + std::to_string(msg_number) + "\r\n";
    int sent = socket_mgr_.Send(sock, cmd, 30, error);
    if (sent < 0) {
        return {false, "Failed to send DELE command - " + error};
    }

    // Receive response
    std::string response = socket_mgr_.ReceiveLine(sock, 30, error);
    if (response.empty()) {
        return {false, "Failed to receive DELE response - " + error};
    }

    if (!IsOk(response)) {
        return {false, "DELE failed: " + ExtractErrorText(response)};
    }

    return {true, ""};
}

Pop3Result POP3_Client::Quit(SOCKET sock) {
    std::string error;

    // Send QUIT command
    std::string cmd = "QUIT\r\n";
    int sent = socket_mgr_.Send(sock, cmd, 30, error);
    if (sent < 0) {
        return {false, "Failed to send QUIT command - " + error};
    }

    // Receive response
    std::string response = socket_mgr_.ReceiveLine(sock, 30, error);
    if (response.empty()) {
        return {false, "Failed to receive QUIT response - " + error};
    }

    if (!IsOk(response)) {
        return {false, "QUIT failed: " + ExtractErrorText(response)};
    }

    return {true, ""};
}

std::string POP3_Client::ReadMultiLine(SOCKET sock, std::string& out_error) {
    out_error.clear();
    std::string result;

    while (true) {
        std::string error;
        std::string line = socket_mgr_.ReceiveLine(sock, 30, error);
        if (line.empty()) {
            out_error = "Failed to read line in multi-line response - " + error;
            return "";
        }

        // Check for dot-termination: a line that is exactly ".\r\n"
        if (line == ".\r\n" || line == ".\n") {
            break;
        }

        // Dot-unstuffing: if line starts with "..", remove one leading dot
        if (line.size() >= 2 && line[0] == '.' && line[1] == '.') {
            line = line.substr(1);
        }

        result += line;
    }

    return result;
}

bool POP3_Client::IsOk(const std::string& response) {
    // Check if response starts with "+OK"
    return response.size() >= 3 && response.substr(0, 3) == "+OK";
}

std::string POP3_Client::ExtractErrorText(const std::string& response) {
    // Extract text after "-ERR " prefix, or return the full response if format unexpected
    if (response.size() > 5 && response.substr(0, 5) == "-ERR ") {
        // Strip trailing CRLF if present
        std::string text = response.substr(5);
        while (!text.empty() && (text.back() == '\r' || text.back() == '\n')) {
            text.pop_back();
        }
        return text;
    }
    // Return trimmed response as-is
    std::string text = response;
    while (!text.empty() && (text.back() == '\r' || text.back() == '\n')) {
        text.pop_back();
    }
    return text;
}
