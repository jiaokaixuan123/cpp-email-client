#ifndef SMTP_CLIENT_H
#define SMTP_CLIENT_H

#include <winsock2.h>
#include <string>
#include <cstdint>
#include <functional>

class Socket_Manager;

enum class SmtpState {
    Disconnected,
    Connected,
    Greeted,
    Authenticated,
    MailFrom,
    RcptTo,
    Data,
    Quit
};

struct SmtpResult {
    bool success;
    std::string error_message;
};

class SMTP_Client {
public:
    explicit SMTP_Client(Socket_Manager& socket_mgr);

    // Send a complete email. Handles full SMTP session lifecycle.
    SmtpResult SendEmail(const std::string& smtp_server, uint16_t port,
                         const std::string& username, const std::string& password,
                         const std::string& from, const std::string& to,
                         const std::string& subject, const std::string& body);

private:
    SmtpResult DoEhloHelo(SOCKET sock);
    SmtpResult DoAuth(SOCKET sock, const std::string& user, const std::string& pass);
    SmtpResult DoMailFrom(SOCKET sock, const std::string& from);
    SmtpResult DoRcptTo(SOCKET sock, const std::string& to);
    SmtpResult DoData(SOCKET sock, const std::string& from, const std::string& to,
                      const std::string& subject, const std::string& body);
    SmtpResult DoQuit(SOCKET sock);

    // Parse SMTP response code from response line.
    int ParseResponseCode(const std::string& response);

    // Retry a command up to max_retries times on 4xx responses.
    SmtpResult RetryOnTransient(std::function<SmtpResult()> command, int max_retries);

    // Apply dot-stuffing to message body.
    std::string DotStuff(const std::string& body);

    Socket_Manager& socket_mgr_;
};

#endif // SMTP_CLIENT_H
