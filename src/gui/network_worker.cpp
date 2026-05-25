#include "network_worker.h"
#include "email_parser.h"
#include "email_store.h"
#include "pop3_client.h"
#include "smtp_client.h"
#include "socket_manager.h"

NetworkWorker::NetworkWorker(QObject* parent)
    : QObject(parent)
{
}

void NetworkWorker::doSend(const std::string& smtp_server, uint16_t port,
                           const std::string& username, const std::string& password,
                           const std::string& from, const std::string& to,
                           const std::string& subject, const std::string& body)
{
    emit progressUpdate("Connecting to SMTP server...");

    Socket_Manager socket_mgr;
    SMTP_Client smtp_client(socket_mgr);

    emit progressUpdate("Sending email...");

    SmtpResult result = smtp_client.SendEmail(
        smtp_server, port, username, password, from, to, subject, body);

    if (result.success) {
        emit operationComplete(true, "Email sent successfully");
    } else {
        emit operationComplete(false, QString("Send failed: %1")
            .arg(QString::fromStdString(result.error_message)));
    }
}

void NetworkWorker::doReceive(const std::string& pop3_server, uint16_t port,
                              const std::string& username, const std::string& password,
                              Email_Store* store)
{
    emit progressUpdate("Connecting to POP3 server...");

    Socket_Manager socket_mgr;
    POP3_Client pop3_client(socket_mgr);
    SOCKET sock = INVALID_SOCKET;

    Pop3Result connect_result = pop3_client.Connect(
        pop3_server, port, username, password, sock);

    if (!connect_result.success) {
        if (sock != INVALID_SOCKET) {
            socket_mgr.Close(sock);
        }
        emit operationComplete(false, QString("Receive failed: %1")
            .arg(QString::fromStdString(connect_result.error_message)));
        return;
    }

    emit progressUpdate("Checking mailbox...");

    MailboxStat stat;
    Pop3Result stat_result = pop3_client.Stat(sock, stat);

    if (!stat_result.success) {
        pop3_client.Quit(sock);
        socket_mgr.Close(sock);
        emit operationComplete(false, QString("Receive failed: %1")
            .arg(QString::fromStdString(stat_result.error_message)));
        return;
    }

    int success_count = 0;
    int failure_count = 0;

    for (int i = 1; i <= stat.message_count; ++i) {
        emit progressUpdate(QString("Processing message %1 of %2...")
            .arg(i).arg(stat.message_count));

        // Get unique ID for this message
        std::string uid;
        Pop3Result uidl_result = pop3_client.GetUidl(sock, i, uid);

        if (!uidl_result.success) {
            failure_count++;
            continue;
        }

        // Check if UID already exists (deduplication)
        if (store->UidExists(uid)) {
            continue;
        }

        // Retrieve the message
        std::string raw_content;
        Pop3Result retr_result = pop3_client.Retrieve(sock, i, raw_content);

        if (!retr_result.success) {
            failure_count++;
            continue;
        }

        // Parse with EmailParser
        ParsedEmail parsed = EmailParser::Parse(raw_content);

        // Create StoredEmail from parsed data + uid
        StoredEmail stored;
        stored.id = 0;
        stored.sender = parsed.from;
        stored.recipient = parsed.to;
        stored.subject = parsed.subject;
        stored.body = parsed.body;
        stored.date = parsed.date;
        stored.uid = uid;

        // Store in database
        std::string store_error;
        if (store->StoreEmail(stored, store_error)) {
            success_count++;
        } else {
            failure_count++;
        }
    }

    // End POP3 session
    pop3_client.Quit(sock);
    socket_mgr.Close(sock);

    if (failure_count > 0) {
        emit operationComplete(true, QString("Received %1 new emails, %2 failed")
            .arg(success_count).arg(failure_count));
    } else {
        emit operationComplete(true, QString("Received %1 new emails").arg(success_count));
    }
}

void NetworkWorker::doDelete(const std::string& pop3_server, uint16_t port,
                             const std::string& username, const std::string& password,
                             const std::string& uid, Email_Store* store)
{
    emit progressUpdate("Connecting to POP3 server...");

    Socket_Manager socket_mgr;
    POP3_Client pop3_client(socket_mgr);
    SOCKET sock = INVALID_SOCKET;

    Pop3Result connect_result = pop3_client.Connect(
        pop3_server, port, username, password, sock);

    if (!connect_result.success) {
        if (sock != INVALID_SOCKET) {
            socket_mgr.Close(sock);
        }
        emit operationComplete(false, "Delete failed: connection error");
        return;
    }

    emit progressUpdate("Finding message on server...");

    // Issue STAT to get message count
    MailboxStat stat;
    Pop3Result stat_result = pop3_client.Stat(sock, stat);

    if (!stat_result.success) {
        pop3_client.Quit(sock);
        socket_mgr.Close(sock);
        emit operationComplete(false, QString("Delete failed: %1")
            .arg(QString::fromStdString(stat_result.error_message)));
        return;
    }

    // Find the message by UID
    int target_msg_number = -1;
    for (int i = 1; i <= stat.message_count; ++i) {
        std::string msg_uid;
        Pop3Result uidl_result = pop3_client.GetUidl(sock, i, msg_uid);
        if (uidl_result.success && msg_uid == uid) {
            target_msg_number = i;
            break;
        }
    }

    if (target_msg_number == -1) {
        pop3_client.Quit(sock);
        socket_mgr.Close(sock);
        emit operationComplete(false, "Delete failed: message not found on server");
        return;
    }

    emit progressUpdate("Deleting message...");

    // Issue DELE command
    Pop3Result dele_result = pop3_client.Delete(sock, target_msg_number);

    if (!dele_result.success) {
        pop3_client.Quit(sock);
        socket_mgr.Close(sock);
        emit operationComplete(false, QString("Delete failed: %1")
            .arg(QString::fromStdString(dele_result.error_message)));
        return;
    }

    // Issue QUIT to commit the deletion
    Pop3Result quit_result = pop3_client.Quit(sock);
    socket_mgr.Close(sock);

    if (quit_result.success) {
        // Remove from local database
        std::string delete_error;
        store->DeleteEmail(uid, delete_error);
        emit operationComplete(true, "Email deleted successfully");
    } else {
        emit operationComplete(false, QString("Delete failed: %1")
            .arg(QString::fromStdString(quit_result.error_message)));
    }
}
