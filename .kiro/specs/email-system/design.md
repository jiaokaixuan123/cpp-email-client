# Design Document: Email System

## Overview

This document describes the technical design for a C++ email system that implements SMTP and POP3 protocols using raw Winsock socket programming on Windows. The system provides a graphical user interface for composing, sending, receiving, reading, and deleting emails, with MySQL for local storage.

The system is structured as a layered architecture: a socket layer handles raw TCP communication, protocol layers implement SMTP and POP3 state machines, a data layer persists emails and settings to a database, and a GUI layer provides user interaction. All network operations are performed asynchronously relative to the GUI to maintain responsiveness.

### Key Design Decisions

- **Raw Winsock API**: No high-level networking libraries. All TCP communication uses `WSAStartup`, `socket`, `connect`, `send`, `recv`, `closesocket`, and `WSACleanup` directly.
- **State-machine protocol clients**: SMTP and POP3 sessions are modeled as explicit state machines, making transitions and error handling deterministic.
- **Threaded network operations**: Network I/O runs on a background thread to keep the GUI responsive. Results are marshalled back to the GUI thread via message passing.
- **MySQL via C connector**: Database access uses the MySQL C client library (libmysqlclient) for direct SQL execution.
- **Win32 or Qt GUI**: The GUI uses either the native Win32 API or a cross-platform C++ framework (Qt) compatible with Windows.

## Architecture

```mermaid
graph TD
    subgraph GUI Layer
        A[Main Window]
        B[Email Composer]
        C[Settings View]
        D[Email List / Content Display]
    end

    subgraph Protocol Layer
        E[SMTP_Client]
        F[POP3_Client]
    end

    subgraph Network Layer
        G[Socket_Manager]
    end

    subgraph Data Layer
        H[Email_Store]
        I[Config_Store]
    end

    subgraph External
        J[(SMTP Server)]
        K[(POP3 Server)]
        L[(MySQL)]
    end

    A --> B
    A --> C
    A --> D
    A --> E
    A --> F
    A --> H

    E --> G
    F --> G
    G --> J
    G --> K

    H --> L
    I --> L
```

### Layer Responsibilities

| Layer | Responsibility |
|-------|---------------|
| GUI Layer | User interaction, input validation, display, threading coordination |
| Protocol Layer | SMTP/POP3 command sequencing, response parsing, error handling |
| Network Layer | Raw TCP socket lifecycle, DNS resolution, send/recv with timeouts |
| Data Layer | SQL queries, email persistence, configuration persistence, duplicate detection |

## Components and Interfaces

### Socket_Manager

Manages the Winsock lifecycle and individual TCP connections.

```cpp
class Socket_Manager {
public:
    // Initialize Winsock 2.2. Returns error message on failure.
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
```

### SMTP_Client

Implements the SMTP protocol state machine.

```cpp
enum class SmtpState {
    Disconnected, Connected, Greeted, Authenticated,
    MailFrom, RcptTo, Data, Quit
};

struct SmtpResult {
    bool success;
    std::string error_message;  // includes error code if applicable
};

class SMTP_Client {
public:
    SMTP_Client(Socket_Manager& socket_mgr);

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

    // Base64 encode for AUTH LOGIN.
    std::string Base64Encode(const std::string& input);

    Socket_Manager& socket_mgr_;
};
```

### POP3_Client

Implements the POP3 protocol state machine.

```cpp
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

struct RetrievedEmail {
    int number;
    std::string raw_content;
    std::string uid;  // from UIDL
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

    // Check if response starts with +OK or -ERR.
    bool IsOk(const std::string& response);
    std::string ExtractErrorText(const std::string& response);

    Socket_Manager& socket_mgr_;
};
```

### Email Parser

Parses raw email messages into structured data.

```cpp
struct ParsedEmail {
    std::string from;
    std::string to;
    std::string subject;
    std::string date;
    std::string body;
    std::string raw_content;  // preserved for fallback display
    bool parse_error;         // true if any header could not be extracted
    std::string parse_error_details;
};

class EmailParser {
public:
    // Parse a raw email string into structured fields.
    static ParsedEmail Parse(const std::string& raw_email);

    // Format an email for SMTP DATA transmission (construct headers + body).
    static std::string Format(const std::string& from, const std::string& to,
                              const std::string& subject, const std::string& body);
};
```

### Email_Store

Database access layer for email persistence and configuration.

```cpp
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
    std::string password;  // stored encrypted or plaintext for academic scope
};

class Email_Store {
public:
    // Connect to database. Returns error on failure.
    std::string Connect(const std::string& connection_string);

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
    // MySQL connection handle
    MYSQL* db_handle_;
    bool connected_;
};
```

### Validation Utilities

Input validation functions used by both the GUI and protocol layers.

```cpp
class Validator {
public:
    // Validate email address format: local-part@domain, domain has at least one dot.
    static bool IsValidEmail(const std::string& address);

    // Validate port number is in range [1, 65535].
    static bool IsValidPort(const std::string& port_str);
    static bool IsValidPort(int port);

    // Validate field length against maximum.
    static bool IsWithinLength(const std::string& value, size_t max_length);
};
```

## Data Models

### Database Schema

```sql
CREATE TABLE emails (
    id          INT AUTO_INCREMENT PRIMARY KEY,
    sender      VARCHAR(320) NOT NULL,
    recipient   VARCHAR(320) NOT NULL,
    subject     VARCHAR(998),
    body        TEXT,
    date        DATETIME,
    uid         VARCHAR(255) UNIQUE NOT NULL,
    created_at  DATETIME DEFAULT CURRENT_TIMESTAMP
);

CREATE INDEX idx_emails_date ON emails(date DESC);

CREATE TABLE account_config (
    id            INT AUTO_INCREMENT PRIMARY KEY,
    smtp_server   VARCHAR(253) NOT NULL,
    smtp_port     INT NOT NULL,
    pop3_server   VARCHAR(253) NOT NULL,
    pop3_port     INT NOT NULL,
    email_address VARCHAR(254) NOT NULL,
    username      VARCHAR(128) NOT NULL,
    password      VARCHAR(128) NOT NULL,
    updated_at    DATETIME DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP,
    CHECK (smtp_port BETWEEN 1 AND 65535),
    CHECK (pop3_port BETWEEN 1 AND 65535)
);
```

### State Machines

#### SMTP Session State Machine

```mermaid
stateDiagram-v2
    [*] --> Disconnected
    Disconnected --> Connected : connect()
    Connected --> Greeted : EHLO/HELO OK
    Greeted --> Authenticated : AUTH LOGIN OK
    Greeted --> MailFrom : (no auth needed)
    Authenticated --> MailFrom : MAIL FROM OK
    MailFrom --> RcptTo : RCPT TO OK
    RcptTo --> Data : DATA 354
    Data --> Quit : message sent OK
    Quit --> [*] : QUIT

    Connected --> [*] : connection error
    Greeted --> [*] : auth failure (5xx)
    MailFrom --> [*] : permanent error (5xx)
    RcptTo --> [*] : permanent error (5xx)
    Data --> [*] : permanent error (5xx)
```

#### POP3 Session State Machine

```mermaid
stateDiagram-v2
    [*] --> Disconnected
    Disconnected --> Greeting : connect()
    Greeting --> Authorized : USER + PASS OK
    Authorized --> Transaction : STAT/LIST/RETR/DELE
    Transaction --> Update : QUIT
    Update --> [*] : deletions committed

    Greeting --> [*] : auth failure (-ERR)
    Authorized --> [*] : connection lost
    Transaction --> [*] : connection lost (no deletions committed)
```

### Data Flow: Send Email

```mermaid
sequenceDiagram
    participant User
    participant GUI
    participant SMTP_Client
    participant Socket_Manager
    participant SMTP_Server

    User->>GUI: Click Send
    GUI->>GUI: Validate fields
    GUI->>SMTP_Client: SendEmail(params)
    SMTP_Client->>Socket_Manager: Connect(server, port)
    Socket_Manager->>SMTP_Server: TCP SYN
    SMTP_Server-->>Socket_Manager: TCP ACK + 220 greeting
    Socket_Manager-->>SMTP_Client: connected socket
    SMTP_Client->>SMTP_Server: EHLO
    SMTP_Server-->>SMTP_Client: 250 capabilities
    SMTP_Client->>SMTP_Server: AUTH LOGIN
    SMTP_Server-->>SMTP_Client: 235 OK
    SMTP_Client->>SMTP_Server: MAIL FROM:<sender>
    SMTP_Server-->>SMTP_Client: 250 OK
    SMTP_Client->>SMTP_Server: RCPT TO:<recipient>
    SMTP_Server-->>SMTP_Client: 250 OK
    SMTP_Client->>SMTP_Server: DATA
    SMTP_Server-->>SMTP_Client: 354 Start
    SMTP_Client->>SMTP_Server: headers + body + CRLF.CRLF
    SMTP_Server-->>SMTP_Client: 250 OK
    SMTP_Client->>SMTP_Server: QUIT
    SMTP_Server-->>SMTP_Client: 221 Bye
    SMTP_Client-->>GUI: SmtpResult{success}
    GUI-->>User: Status: Sent
```


### Data Flow: Receive Emails

```mermaid
sequenceDiagram
    participant User
    participant GUI
    participant POP3_Client
    participant Socket_Manager
    participant POP3_Server
    participant Email_Store
    participant DB

    User->>GUI: Click Receive
    GUI->>POP3_Client: Connect(server, port, user, pass)
    POP3_Client->>Socket_Manager: Connect(server, 110)
    Socket_Manager->>POP3_Server: TCP SYN
    POP3_Server-->>Socket_Manager: TCP ACK + +OK greeting
    POP3_Client->>POP3_Server: USER username
    POP3_Server-->>POP3_Client: +OK
    POP3_Client->>POP3_Server: PASS password
    POP3_Server-->>POP3_Client: +OK logged in
    POP3_Client->>POP3_Server: STAT
    POP3_Server-->>POP3_Client: +OK 3 messages
    loop For each message
        POP3_Client->>POP3_Server: UIDL n
        POP3_Server-->>POP3_Client: +OK uid
        POP3_Client->>Email_Store: UidExists(uid)?
        Email_Store->>DB: SELECT uid
        DB-->>Email_Store: result
        alt UID not exists
            POP3_Client->>POP3_Server: RETR n
            POP3_Server-->>POP3_Client: message content
            POP3_Client->>Email_Store: StoreEmail(parsed)
            Email_Store->>DB: INSERT
        end
    end
    POP3_Client->>POP3_Server: QUIT
    POP3_Server-->>POP3_Client: +OK
    POP3_Client-->>GUI: results
    GUI-->>User: Email list updated
```

## Correctness Properties

The following correctness properties define the formal specification that the implementation must satisfy. These properties are verifiable through property-based testing.

### Property 1: Socket Resource Safety
**Validates: Requirements 1.4, 1.5, 1.6**
**Property**: Every socket created by Socket_Manager is eventually closed, regardless of whether the operation succeeds or fails.
**Formal**: For all execution paths P through Socket_Manager, if `socket()` returns a valid handle `s`, then `closesocket(s)` is invoked before `P` terminates.

### Property 2: SMTP Command Ordering
**Validates: Requirements 2.4**
**Property**: SMTP commands are always issued in the correct sequence as defined by RFC 5321. No command is issued out of order.
**Formal**: The SMTP_Client state machine transitions are strictly monotonic: Disconnected → Connected → Greeted → [Authenticated] → MailFrom → RcptTo → Data → Quit. No backward transitions are permitted during a single session.

### Property 3: POP3 Deletion Atomicity
**Validates: Requirements 6.2, 6.4**
**Property**: A message is removed from the local database only after the POP3 server has committed the deletion (i.e., QUIT was issued successfully after DELE).
**Formal**: For all messages `m`, `DeleteEmail(m.uid)` in Email_Store is invoked only after `Quit(sock)` returns `Pop3Result{success=true}` in a session where `Delete(sock, m.number)` was previously issued.

### Property 4: Duplicate Prevention
**Validates: Requirements 7.4**
**Property**: No two emails with the same POP3 UIDL identifier are stored in the database.
**Formal**: For all emails `e1, e2` in Email_Store, if `e1.uid == e2.uid` then `e1.id == e2.id` (they are the same record).

### Property 5: SMTP Dot-Stuffing Correctness
**Validates: Requirements 2.5**
**Property**: Any line in the email body that begins with a period is correctly dot-stuffed before transmission, and no line that does not begin with a period is modified.
**Formal**: For all lines `L` in the message body, if `L[0] == '.'` then the transmitted line is `"." + L`. If `L[0] != '.'` then the transmitted line is `L`.

### Property 6: Connection Timeout Guarantee
**Validates: Requirements 1.2, 1.3, 3.9**
**Property**: No network operation blocks indefinitely. Every connect, send, and receive operation completes or fails within the configured timeout.
**Formal**: For all network operations `op` with timeout `T`, `op` returns a result (success or error) within `T + epsilon` seconds, where `epsilon` accounts for OS scheduling overhead.

### Property 7: Email Address Validation Consistency
**Validates: Requirements 4.2**
**Property**: The email validation logic accepts only addresses of the form `local-part@domain` where domain contains at least one dot, and rejects all other inputs.
**Formal**: `IsValidEmail(addr)` returns true if and only if `addr` matches the pattern `[^@]+@[^@]+\.[^@]+` with exactly one `@` character.

### Property 8: GUI Responsiveness Under Network Operations
**Validates: Requirements 8.7**
**Property**: The GUI remains responsive to user input while network operations are in progress. No network call blocks the GUI thread.
**Formal**: For all network operations `op` invoked from the GUI, `op` executes on a thread `T` where `T != GUI_thread`.

## Error Handling

### Error Categories

| Category | Source | Handling Strategy |
|----------|--------|-------------------|
| Network Timeout | Socket_Manager | Return timeout error with server address; close socket |
| Connection Refused | Socket_Manager | Return error with Winsock error code; no retry |
| SMTP Permanent Error (5xx) | SMTP_Client | Abort operation; report error code and message to user |
| SMTP Transient Error (4xx) | SMTP_Client | Retry up to 2 times; then report failure |
| POP3 -ERR Response | POP3_Client | Report failed command and server error text to user |
| Database Unavailable | Email_Store | Disable DB-dependent operations; show error in GUI |
| Database Write Failure | Email_Store | Skip failed record; continue processing; report count |
| Invalid User Input | GUI/Validator | Display field-specific error; prevent operation |
| Parse Error | EmailParser | Display raw content; indicate missing fields |

### Error Propagation Flow

```
Socket_Manager → returns std::string error with Winsock code
    ↓
Protocol Client (SMTP/POP3) → wraps in Result struct {success, error_message}
    ↓
GUI Layer → displays error in status bar or dialog
```

### Resource Cleanup on Error

All error paths follow RAII principles:
1. Socket_Manager closes sockets in destructors and error branches
2. Database connections are closed in Email_Store destructor
3. Winsock is cleaned up via a static cleanup call at application exit
4. Background threads are joined before application shutdown

## Testing Strategy

### Unit Tests

| Component | Test Focus | Approach |
|-----------|-----------|----------|
| Socket_Manager | Initialization, timeout behavior, error codes | Mock Winsock calls; test with loopback server |
| SMTP_Client | State transitions, command formatting, dot-stuffing, Base64 encoding | Mock Socket_Manager; verify sent commands |
| POP3_Client | State transitions, multi-line parsing, UIDL extraction | Mock Socket_Manager; feed scripted responses |
| EmailParser | Header extraction, body separation, malformed input handling | Direct function calls with known inputs |
| Email_Store | CRUD operations, duplicate detection, config persistence | Test database instance; verify SQL results |
| Validator | Email format, port range, field length | Direct function calls with boundary values |

### Property-Based Tests

Each correctness property maps to one or more property-based tests:

| Property | PBT Strategy |
|----------|-------------|
| CP-1: Socket Resource Safety | Generate random sequences of connect/send/recv/error; verify all sockets closed |
| CP-2: SMTP Command Ordering | Generate random SMTP server responses; verify command sequence never violates order |
| CP-3: POP3 Deletion Atomicity | Generate sessions with DELE followed by success/failure QUIT; verify DB state consistency |
| CP-4: Duplicate Prevention | Generate email batches with repeated UIDs; verify unique constraint holds |
| CP-5: Dot-Stuffing Correctness | Generate random email bodies including lines starting with periods; verify stuffing/unstuffing roundtrip |
| CP-6: Connection Timeout | Generate slow/unresponsive mock servers; verify operations return within timeout bounds |
| CP-7: Email Validation | Generate random strings; verify acceptance matches the defined regex pattern |
| CP-8: GUI Responsiveness | Invoke network operations; verify GUI thread is never blocked (measure event loop latency) |

### Integration Tests

1. **End-to-End Send**: Configure a local SMTP test server (e.g., smtp4dev); compose and send an email; verify receipt.
2. **End-to-End Receive**: Pre-populate a local POP3 test server; trigger receive; verify emails appear in database and GUI.
3. **Delete Flow**: Retrieve emails, delete one, verify server marks deletion after QUIT, verify local DB removal.
4. **Duplicate Handling**: Retrieve same mailbox twice; verify no duplicate entries in database.
5. **Error Recovery**: Simulate server disconnection mid-session; verify error reported and resources cleaned up.

### Test Framework

- **C++ Test Framework**: Google Test (gtest) for unit and integration tests
- **Property-Based Testing**: RapidCheck (C++ PBT library) for property-based tests
- **Mock Server**: Custom loopback TCP server for protocol testing, or smtp4dev/Mailtrap for integration
- **Database Testing**: Dedicated test database instance with setup/teardown scripts
