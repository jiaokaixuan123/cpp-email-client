#ifndef POP3_CLIENT_H
#define POP3_CLIENT_H

#include "socket_manager.h"
#include <vector>
#include <string>
#include <cstdint>

enum class Pop3State {
    Disconnected, Greeting, Authorized, Transaction, Update
};

struct Pop3Result {
    bool success;
    std::string error_message;
};

struct MailboxStat {
    int message_count;
    int total_size;
};

struct MessageInfo {
    int number;
    int size;
};

class POP3_Client {
public:
    POP3_Client(Socket_Manager& socket_mgr);

    // Connect and authenticate. Returns session socket on success.
    Pop3Result Connect(const std::string& server, uint16_t port,
                       const std::string& username, const std::string& password,
                       SOCKET& out_socket);

    // Get mailbox statistics (STAT command).
    Pop3Result Stat(SOCKET sock, MailboxStat& out_stat);

    // List messages (LIST command).
    Pop3Result List(SOCKET sock, std::vector<MessageInfo>& out_list);

    // Retrieve a specific message (RETR command).
    Pop3Result Retrieve(SOCKET sock, int msg_number, std::string& out_content);

    // Get unique ID for a message (UIDL command).
    Pop3Result GetUidl(SOCKET sock, int msg_number, std::string& out_uid);

    // Mark message for deletion (DELE command).
    Pop3Result Delete(SOCKET sock, int msg_number);

    // End session, commit deletions (QUIT command).
    Pop3Result Quit(SOCKET sock);

private:
    // Read multi-line response until dot-termination.
    std::string ReadMultiLine(SOCKET sock, std::string& out_error);

    // Check if response starts with +OK.
    bool IsOk(const std::string& response);

    // Extract error text from -ERR response.
    std::string ExtractErrorText(const std::string& response);

    Socket_Manager& socket_mgr_;
};

#endif // POP3_CLIENT_H
