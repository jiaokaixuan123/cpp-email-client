#ifndef SOCKET_MANAGER_H
#define SOCKET_MANAGER_H

#include <winsock2.h>
#include <ws2tcpip.h>
#include <string>
#include <cstdint>

#pragma comment(lib, "ws2_32.lib")

class Socket_Manager {
public:
    // Initialize Winsock 2.2. Returns error message on failure, empty string on success.
    static std::string Initialize();

    // Cleanup Winsock resources.
    static void Cleanup();

    // Resolve hostname and connect to server:port.
    // Returns connected socket or INVALID_SOCKET with error in out_error.
    SOCKET Connect(const std::string& hostname, uint16_t port,
                   int timeout_seconds, std::string& out_error);

    // Send data over socket. Returns bytes sent or -1 with error.
    int Send(SOCKET sock, const std::string& data,
             int timeout_seconds, std::string& out_error);

    // Receive data from socket until delimiter or timeout.
    // Returns received data or empty string with error.
    std::string Receive(SOCKET sock, int timeout_seconds,
                        std::string& out_error);

    // Receive a single line (terminated by CRLF).
    std::string ReceiveLine(SOCKET sock, int timeout_seconds,
                            std::string& out_error);

    // Close socket and release resources.
    void Close(SOCKET sock);
};

#endif // SOCKET_MANAGER_H
