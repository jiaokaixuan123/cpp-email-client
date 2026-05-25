#include "socket_manager.h"

std::string Socket_Manager::Initialize() {
    WSADATA wsa_data;
    int result = WSAStartup(MAKEWORD(2, 2), &wsa_data);
    if (result != 0) {
        return "WSAStartup failed with error code: " + std::to_string(result);
    }
    return "";
}

void Socket_Manager::Cleanup() {
    WSACleanup();
}

SOCKET Socket_Manager::Connect(const std::string& hostname, uint16_t port,
                               int timeout_seconds, std::string& out_error) {
    // Step 1: Resolve hostname using getaddrinfo
    struct addrinfo hints = {};
    hints.ai_family = AF_INET;
    hints.ai_socktype = SOCK_STREAM;
    hints.ai_protocol = IPPROTO_TCP;

    std::string port_str = std::to_string(port);
    struct addrinfo* addr_result = nullptr;

    int resolve_status = getaddrinfo(hostname.c_str(), port_str.c_str(), &hints, &addr_result);
    if (resolve_status != 0) {
        out_error = "DNS resolution failed for " + hostname + ":" + port_str +
                    " with error code: " + std::to_string(resolve_status);
        return INVALID_SOCKET;
    }

    // Step 2: Create TCP socket
    SOCKET sock = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (sock == INVALID_SOCKET) {
        int err = WSAGetLastError();
        out_error = "Socket creation failed for " + hostname + ":" + port_str +
                    " with Winsock error code: " + std::to_string(err);
        freeaddrinfo(addr_result);
        return INVALID_SOCKET;
    }

    // Step 3: Set socket to non-blocking mode
    u_long mode = 1;
    if (ioctlsocket(sock, FIONBIO, &mode) != 0) {
        int err = WSAGetLastError();
        out_error = "Failed to set non-blocking mode for " + hostname + ":" + port_str +
                    " with Winsock error code: " + std::to_string(err);
        closesocket(sock);
        freeaddrinfo(addr_result);
        return INVALID_SOCKET;
    }

    // Step 4: Initiate non-blocking connect
    int connect_result = connect(sock, addr_result->ai_addr,
                                 static_cast<int>(addr_result->ai_addrlen));
    freeaddrinfo(addr_result);

    if (connect_result == SOCKET_ERROR) {
        int err = WSAGetLastError();
        if (err != WSAEWOULDBLOCK) {
            // Immediate failure (not the expected WOULDBLOCK for non-blocking)
            out_error = "Connect failed for " + hostname + ":" + port_str +
                        " with Winsock error code: " + std::to_string(err);
            closesocket(sock);
            return INVALID_SOCKET;
        }
    }

    // Step 5: Wait for connection with select() and the configured timeout
    fd_set write_set;
    fd_set except_set;
    FD_ZERO(&write_set);
    FD_ZERO(&except_set);
    FD_SET(sock, &write_set);
    FD_SET(sock, &except_set);

    struct timeval tv;
    tv.tv_sec = timeout_seconds;
    tv.tv_usec = 0;

    int select_result = select(0, nullptr, &write_set, &except_set, &tv);

    if (select_result == 0) {
        // Timeout
        out_error = "Connection timed out after " + std::to_string(timeout_seconds) +
                    " seconds for " + hostname + ":" + port_str;
        closesocket(sock);
        return INVALID_SOCKET;
    }

    if (select_result == SOCKET_ERROR) {
        int err = WSAGetLastError();
        out_error = "select() failed for " + hostname + ":" + port_str +
                    " with Winsock error code: " + std::to_string(err);
        closesocket(sock);
        return INVALID_SOCKET;
    }

    // Step 6: Check connection result using getsockopt with SO_ERROR
    if (FD_ISSET(sock, &except_set)) {
        int sock_error = 0;
        int opt_len = sizeof(sock_error);
        getsockopt(sock, SOL_SOCKET, SO_ERROR, reinterpret_cast<char*>(&sock_error), &opt_len);
        out_error = "Connection failed for " + hostname + ":" + port_str +
                    " with Winsock error code: " + std::to_string(sock_error);
        closesocket(sock);
        return INVALID_SOCKET;
    }

    if (FD_ISSET(sock, &write_set)) {
        int sock_error = 0;
        int opt_len = sizeof(sock_error);
        getsockopt(sock, SOL_SOCKET, SO_ERROR, reinterpret_cast<char*>(&sock_error), &opt_len);
        if (sock_error != 0) {
            out_error = "Connection failed for " + hostname + ":" + port_str +
                        " with Winsock error code: " + std::to_string(sock_error);
            closesocket(sock);
            return INVALID_SOCKET;
        }
    }

    // Step 7: Set socket back to blocking mode
    mode = 0;
    if (ioctlsocket(sock, FIONBIO, &mode) != 0) {
        int err = WSAGetLastError();
        out_error = "Failed to restore blocking mode for " + hostname + ":" + port_str +
                    " with Winsock error code: " + std::to_string(err);
        closesocket(sock);
        return INVALID_SOCKET;
    }

    // Step 9: Return the connected socket
    return sock;
}

std::string Socket_Manager::Receive(SOCKET sock, int timeout_seconds,
                                    std::string& out_error) {
    // Use select() with read fd_set to wait for data with the given timeout
    fd_set read_set;
    FD_ZERO(&read_set);
    FD_SET(sock, &read_set);

    struct timeval tv;
    tv.tv_sec = timeout_seconds;
    tv.tv_usec = 0;

    int select_result = select(0, &read_set, nullptr, nullptr, &tv);

    if (select_result == 0) {
        out_error = "Receive timed out after " + std::to_string(timeout_seconds) + " seconds";
        return "";
    }

    if (select_result == SOCKET_ERROR) {
        int err = WSAGetLastError();
        out_error = "select() failed during receive with Winsock error code: " + std::to_string(err);
        return "";
    }

    // Socket is ready for reading — recv available data
    char buffer[4096];
    int bytes_received = recv(sock, buffer, sizeof(buffer), 0);

    if (bytes_received == SOCKET_ERROR) {
        int err = WSAGetLastError();
        out_error = "recv() failed with Winsock error code: " + std::to_string(err);
        return "";
    }

    if (bytes_received == 0) {
        out_error = "Connection closed by remote host";
        return "";
    }

    return std::string(buffer, bytes_received);
}

std::string Socket_Manager::ReceiveLine(SOCKET sock, int timeout_seconds,
                                        std::string& out_error) {
    std::string line;

    while (true) {
        // Use select() with read fd_set before each recv() call for timeout enforcement
        fd_set read_set;
        FD_ZERO(&read_set);
        FD_SET(sock, &read_set);

        struct timeval tv;
        tv.tv_sec = timeout_seconds;
        tv.tv_usec = 0;

        int select_result = select(0, &read_set, nullptr, nullptr, &tv);

        if (select_result == 0) {
            out_error = "ReceiveLine timed out after " + std::to_string(timeout_seconds) + " seconds";
            return "";
        }

        if (select_result == SOCKET_ERROR) {
            int err = WSAGetLastError();
            out_error = "select() failed during ReceiveLine with Winsock error code: " + std::to_string(err);
            return "";
        }

        // Read one byte at a time to detect CRLF boundary precisely
        char ch;
        int bytes_received = recv(sock, &ch, 1, 0);

        if (bytes_received == SOCKET_ERROR) {
            int err = WSAGetLastError();
            out_error = "recv() failed during ReceiveLine with Winsock error code: " + std::to_string(err);
            return "";
        }

        if (bytes_received == 0) {
            out_error = "Connection closed by remote host during ReceiveLine";
            return "";
        }

        line += ch;

        // Check if line ends with CRLF (\r\n)
        if (line.size() >= 2 && line[line.size() - 2] == '\r' && line[line.size() - 1] == '\n') {
            return line;
        }
    }
}

void Socket_Manager::Close(SOCKET sock) {
    if (sock != INVALID_SOCKET) {
        closesocket(sock);
    }
}

int Socket_Manager::Send(SOCKET sock, const std::string& data,
                         int timeout_seconds, std::string& out_error) {
    int total_sent = 0;
    int data_len = static_cast<int>(data.size());
    const char* buffer = data.c_str();

    while (total_sent < data_len) {
        // Use select() to wait until socket is ready for writing
        fd_set write_set;
        FD_ZERO(&write_set);
        FD_SET(sock, &write_set);

        struct timeval tv;
        tv.tv_sec = timeout_seconds;
        tv.tv_usec = 0;

        int select_result = select(0, nullptr, &write_set, nullptr, &tv);

        if (select_result == 0) {
            out_error = "Send timed out after " + std::to_string(timeout_seconds) + " seconds";
            return -1;
        }

        if (select_result == SOCKET_ERROR) {
            int err = WSAGetLastError();
            out_error = "select() failed during send with Winsock error code: " + std::to_string(err);
            return -1;
        }

        // Socket is ready for writing — send remaining data
        int bytes_sent = send(sock, buffer + total_sent, data_len - total_sent, 0);

        if (bytes_sent == SOCKET_ERROR) {
            int err = WSAGetLastError();
            out_error = "send() failed with Winsock error code: " + std::to_string(err);
            return -1;
        }

        total_sent += bytes_sent;
    }

    return total_sent;
}
