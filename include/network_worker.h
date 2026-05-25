#ifndef NETWORK_WORKER_H
#define NETWORK_WORKER_H

#include <QObject>
#include <QString>
#include <string>
#include <cstdint>

class Email_Store;

class NetworkWorker : public QObject {
    Q_OBJECT

public:
    enum class OperationType { Send, Receive, Delete };

    explicit NetworkWorker(QObject* parent = nullptr);

public slots:
    void doSend(const std::string& smtp_server, uint16_t port,
                const std::string& username, const std::string& password,
                const std::string& from, const std::string& to,
                const std::string& subject, const std::string& body);

    void doReceive(const std::string& pop3_server, uint16_t port,
                   const std::string& username, const std::string& password,
                   Email_Store* store);

    void doDelete(const std::string& pop3_server, uint16_t port,
                  const std::string& username, const std::string& password,
                  const std::string& uid, Email_Store* store);

signals:
    void operationComplete(bool success, const QString& message);
    void progressUpdate(const QString& status);
};

#endif // NETWORK_WORKER_H
