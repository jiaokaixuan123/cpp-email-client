#include "smtp_client.h"
#include "socket_manager.h"
#include "email_parser.h"
#include "base64.h"

#include <functional>
#include <string>
#include <sstream>

// Timeout constants (seconds)
static constexpr int kConnectTimeout = 30;
static constexpr int kOperationTimeout = 30;

SMTP_Client::SMTP_Client(Socket_Manager& socket_mgr)
    : socket_mgr_(socket_mgr) {
}

SmtpResult SMTP_Client::SendEmail(const std::string& smtp_server, uint16_t port,
                                   const std::string& username, const std::string& password,
                                   const std::string& from, const std::string& to,
                                   const std::string& subject, const std::string& body) {
    // Connect to SMTP server
    std::string connect_error;
    SOCKET sock = socket_mgr_.Connect(smtp_server, port, kConnectTimeout, connect_error);
    if (sock == INVALID_SOCKET) {
        return SmtpResult{false, "Connection failed: " + connect_error};
    }

    // Wait for 220 server greeting
    std::string recv_error;
    std::string greeting = socket_mgr_.ReceiveLine(sock, kOperationTimeout, recv_error);
    if (greeting.empty()) {
        socket_mgr_.Close(sock);
        return SmtpResult{false, "Failed to receive server greeting: " + recv_error};
    }

    int greeting_code = ParseResponseCode(greeting);
    if (greeting_code != 220) {
        socket_mgr_.Close(sock);
        return SmtpResult{false, "Unexpected server greeting: " + greeting};
    }

    // EHLO/HELO
    SmtpResult result = DoEhloHelo(sock);
    if (!result.success) {
        socket_mgr_.Close(sock);
        return result;
    }

    // AUTH LOGIN (if credentials provided)
    if (!username.empty() || !password.empty()) {
        result = DoAuth(sock, username, password);
        if (!result.success) {
            socket_mgr_.Close(sock);
            return result;
        }
    }

    // MAIL FROM (with transient error retry)
    result = RetryOnTransient([&]() { return DoMailFrom(sock, from); }, 2);
    if (!result.success) {
        socket_mgr_.Close(sock);
        return result;
    }

    // RCPT TO (with transient error retry)
    result = RetryOnTransient([&]() { return DoRcptTo(sock, to); }, 2);
    if (!result.success) {
        socket_mgr_.Close(sock);
        return result;
    }

    // DATA
    result = DoData(sock, from, to, subject, body);
    if (!result.success) {
        socket_mgr_.Close(sock);
        return result;
    }

    // QUIT
    result = DoQuit(sock);

    // Always close the socket regardless of QUIT result
    socket_mgr_.Close(sock);
    return result;
}

// --- Task 6.2: DoEhloHelo ---

SmtpResult SMTP_Client::DoEhloHelo(SOCKET sock) {
    std::string send_error;
    std::string recv_error;

    // Try EHLO first
    int sent = socket_mgr_.Send(sock, "EHLO localhost\r\n", kOperationTimeout, send_error);
    if (sent < 0) {
        return SmtpResult{false, "EHLO send failed: " + send_error};
    }

    std::string response = socket_mgr_.ReceiveLine(sock, kOperationTimeout, recv_error);
    if (response.empty()) {
        return SmtpResult{false, "EHLO receive failed: " + recv_error};
    }

    int code = ParseResponseCode(response);
    if (code == 250) {
        return SmtpResult{true, ""};
    }

    // EHLO failed (code >= 400), fall back to HELO
    if (code >= 400) {
        sent = socket_mgr_.Send(sock, "HELO localhost\r\n", kOperationTimeout, send_error);
        if (sent < 0) {
            return SmtpResult{false, "HELO send failed: " + send_error};
        }

        response = socket_mgr_.ReceiveLine(sock, kOperationTimeout, recv_error);
        if (response.empty()) {
            return SmtpResult{false, "HELO receive failed: " + recv_error};
        }

        code = ParseResponseCode(response);
        if (code == 250) {
            return SmtpResult{true, ""};
        }

        return SmtpResult{false, "HELO failed with code " + std::to_string(code) + ": " + response};
    }

    return SmtpResult{false, "EHLO failed with code " + std::to_string(code) + ": " + response};
}

// --- Task 6.3: DoAuth ---

SmtpResult SMTP_Client::DoAuth(SOCKET sock, const std::string& user, const std::string& pass) {
    std::string send_error;
    std::string recv_error;

    // Send AUTH LOGIN command
    int sent = socket_mgr_.Send(sock, "AUTH LOGIN\r\n", kOperationTimeout, send_error);
    if (sent < 0) {
        return SmtpResult{false, "AUTH LOGIN send failed: " + send_error};
    }

    std::string response = socket_mgr_.ReceiveLine(sock, kOperationTimeout, recv_error);
    if (response.empty()) {
        return SmtpResult{false, "AUTH LOGIN receive failed: " + recv_error};
    }

    int code = ParseResponseCode(response);
    if (code != 334) {
        return SmtpResult{false, "AUTH LOGIN unexpected response code " + std::to_string(code) + ": " + response};
    }

    // Send Base64-encoded username
    sent = socket_mgr_.Send(sock, Base64Encode(user) + "\r\n", kOperationTimeout, send_error);
    if (sent < 0) {
        return SmtpResult{false, "AUTH username send failed: " + send_error};
    }

    response = socket_mgr_.ReceiveLine(sock, kOperationTimeout, recv_error);
    if (response.empty()) {
        return SmtpResult{false, "AUTH username receive failed: " + recv_error};
    }

    code = ParseResponseCode(response);
    if (code != 334) {
        return SmtpResult{false, "AUTH username unexpected response code " + std::to_string(code) + ": " + response};
    }

    // Send Base64-encoded password
    sent = socket_mgr_.Send(sock, Base64Encode(pass) + "\r\n", kOperationTimeout, send_error);
    if (sent < 0) {
        return SmtpResult{false, "AUTH password send failed: " + send_error};
    }

    response = socket_mgr_.ReceiveLine(sock, kOperationTimeout, recv_error);
    if (response.empty()) {
        return SmtpResult{false, "AUTH password receive failed: " + recv_error};
    }

    code = ParseResponseCode(response);
    if (code != 235) {
        return SmtpResult{false, "Authentication failed with code " + std::to_string(code) + ": " + response};
    }

    return SmtpResult{true, ""};
}

// --- Task 6.4: DoMailFrom and DoRcptTo ---

SmtpResult SMTP_Client::DoMailFrom(SOCKET sock, const std::string& from) {
    std::string send_error;
    std::string recv_error;

    std::string command = "MAIL FROM:<" + from + ">\r\n";
    int sent = socket_mgr_.Send(sock, command, kOperationTimeout, send_error);
    if (sent < 0) {
        return SmtpResult{false, "MAIL FROM send failed: " + send_error};
    }

    std::string response = socket_mgr_.ReceiveLine(sock, kOperationTimeout, recv_error);
    if (response.empty()) {
        return SmtpResult{false, "MAIL FROM receive failed: " + recv_error};
    }

    int code = ParseResponseCode(response);
    if (code != 250) {
        return SmtpResult{false, "MAIL FROM failed with code " + std::to_string(code) + ": " + response};
    }

    return SmtpResult{true, ""};
}

SmtpResult SMTP_Client::DoRcptTo(SOCKET sock, const std::string& to) {
    std::string send_error;
    std::string recv_error;

    std::string command = "RCPT TO:<" + to + ">\r\n";
    int sent = socket_mgr_.Send(sock, command, kOperationTimeout, send_error);
    if (sent < 0) {
        return SmtpResult{false, "RCPT TO send failed: " + send_error};
    }

    std::string response = socket_mgr_.ReceiveLine(sock, kOperationTimeout, recv_error);
    if (response.empty()) {
        return SmtpResult{false, "RCPT TO receive failed: " + recv_error};
    }

    int code = ParseResponseCode(response);
    if (code != 250) {
        return SmtpResult{false, "RCPT TO failed with code " + std::to_string(code) + ": " + response};
    }

    return SmtpResult{true, ""};
}

// --- Task 6.5: DoData ---

SmtpResult SMTP_Client::DoData(SOCKET sock, const std::string& from, const std::string& to,
                                const std::string& subject, const std::string& body) {
    std::string send_error;
    std::string recv_error;

    // Send DATA command
    int sent = socket_mgr_.Send(sock, "DATA\r\n", kOperationTimeout, send_error);
    if (sent < 0) {
        return SmtpResult{false, "DATA send failed: " + send_error};
    }

    // Wait for 354 response (ready to accept data)
    std::string response = socket_mgr_.ReceiveLine(sock, kOperationTimeout, recv_error);
    if (response.empty()) {
        return SmtpResult{false, "DATA receive failed: " + recv_error};
    }

    int code = ParseResponseCode(response);
    if (code != 354) {
        return SmtpResult{false, "DATA command failed with code " + std::to_string(code) + ": " + response};
    }

    // Format email using EmailParser::Format
    std::string formatted_message = EmailParser::Format(from, to, subject, body);

    // Apply dot-stuffing to the body portion
    std::string stuffed_message = DotStuff(formatted_message);

    // Send the formatted message
    sent = socket_mgr_.Send(sock, stuffed_message, kOperationTimeout, send_error);
    if (sent < 0) {
        return SmtpResult{false, "DATA message send failed: " + send_error};
    }

    // Send termination sequence CRLF.CRLF
    sent = socket_mgr_.Send(sock, "\r\n.\r\n", kOperationTimeout, send_error);
    if (sent < 0) {
        return SmtpResult{false, "DATA termination send failed: " + send_error};
    }

    // Wait for 250 response (message accepted)
    response = socket_mgr_.ReceiveLine(sock, kOperationTimeout, recv_error);
    if (response.empty()) {
        return SmtpResult{false, "DATA completion receive failed: " + recv_error};
    }

    code = ParseResponseCode(response);
    if (code != 250) {
        return SmtpResult{false, "DATA rejected with code " + std::to_string(code) + ": " + response};
    }

    return SmtpResult{true, ""};
}

// --- Task 6.6: DoQuit ---

SmtpResult SMTP_Client::DoQuit(SOCKET sock) {
    std::string send_error;
    std::string recv_error;

    int sent = socket_mgr_.Send(sock, "QUIT\r\n", kOperationTimeout, send_error);
    if (sent < 0) {
        return SmtpResult{false, "QUIT send failed: " + send_error};
    }

    std::string response = socket_mgr_.ReceiveLine(sock, kOperationTimeout, recv_error);
    // Even if the response isn't exactly 221, we return success.
    // The session is ending regardless.
    return SmtpResult{true, ""};
}

// --- Task 6.7: ParseResponseCode ---

int SMTP_Client::ParseResponseCode(const std::string& response) {
    if (response.size() < 3) {
        return -1;
    }

    // Check that the first 3 characters are all digits
    for (int i = 0; i < 3; ++i) {
        if (response[i] < '0' || response[i] > '9') {
            return -1;
        }
    }

    try {
        return std::stoi(response.substr(0, 3));
    } catch (...) {
        return -1;
    }
}

// --- Task 6.8: RetryOnTransient ---

SmtpResult SMTP_Client::RetryOnTransient(std::function<SmtpResult()> command, int max_retries) {
    SmtpResult result = command();

    for (int attempt = 0; attempt < max_retries; ++attempt) {
        if (result.success) {
            return result;
        }

        // Check if the error message contains a 4xx code (transient error)
        // Look for a 3-digit code starting with '4' in the error message
        bool is_transient = false;
        const std::string& msg = result.error_message;
        for (size_t i = 0; i + 2 < msg.size(); ++i) {
            if (msg[i] == '4' && msg[i + 1] >= '0' && msg[i + 1] <= '9' &&
                msg[i + 2] >= '0' && msg[i + 2] <= '9') {
                // Verify it's a standalone code (not part of a longer number)
                bool before_ok = (i == 0) || !std::isdigit(static_cast<unsigned char>(msg[i - 1]));
                bool after_ok = (i + 3 >= msg.size()) || !std::isdigit(static_cast<unsigned char>(msg[i + 3]));
                if (before_ok && after_ok) {
                    is_transient = true;
                    break;
                }
            }
        }

        if (!is_transient) {
            // Permanent error (5xx) or other non-transient failure — return immediately
            return result;
        }

        // Retry the command
        result = command();
    }

    return result;
}

// --- Task 6.9: DotStuff ---

std::string SMTP_Client::DotStuff(const std::string& body) {
    std::string result;
    result.reserve(body.size() + 64);  // reserve extra space for dot-stuffing

    size_t pos = 0;
    while (pos < body.size()) {
        // Find the end of the current line
        size_t crlf_pos = body.find("\r\n", pos);

        std::string line;
        if (crlf_pos != std::string::npos) {
            line = body.substr(pos, crlf_pos - pos);
            pos = crlf_pos + 2;  // skip past \r\n
        } else {
            // Last line without \r\n terminator
            line = body.substr(pos);
            pos = body.size();
        }

        // If line starts with '.', prepend an additional '.'
        if (!line.empty() && line[0] == '.') {
            result += '.';
        }

        result += line;

        // Re-append the line ending
        if (crlf_pos != std::string::npos) {
            result += "\r\n";
        }
    }

    return result;
}
