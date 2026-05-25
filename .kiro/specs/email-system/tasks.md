# Implementation Plan: Email System

## Overview

Implementation plan for a C++ email system on Windows using raw Winsock socket programming, implementing SMTP and POP3 protocols from scratch, with a Qt GUI and MySQL database backend.

## Tasks

- [x] 1. Project Setup and Build System
  - [x] 1.1. Create CMakeLists.txt with project configuration, C++17 standard, and link targets for ws2_32 (Winsock), libmysql, and Qt5 Widgets
  - [x] 1.2. Create directory structure: src/, src/network/, src/protocol/, src/data/, src/gui/, src/utils/, include/, tests/, sql/
  - [x] 1.3. Create main.cpp entry point that initializes Winsock, connects to MySQL, and launches the Qt GUI application
  - [x] 1.4. Create sql/schema.sql with the emails and account_config table definitions for MySQL
- [x] 2. Socket_Manager Implementation
  - [x] 2.1. Implement Socket_Manager::Initialize() and Socket_Manager::Cleanup() for Winsock 2.2 lifecycle management
  - [x] 2.2. Implement Socket_Manager::Connect() with DNS resolution via getaddrinfo, non-blocking connect, and configurable timeout using select()
  - [x] 2.3. Implement Socket_Manager::Send() with timeout using select() and error handling returning Winsock error codes
  - [x] 2.4. Implement Socket_Manager::Receive() and Socket_Manager::ReceiveLine() with CRLF detection and per-operation 30-second timeout
  - [x] 2.5. Implement Socket_Manager::Close() for socket resource cleanup
- [x] 3. Validation Utilities
  - [x] 3.1. Implement Validator::IsValidEmail() checking for exactly one '@' character, non-empty local-part, and domain containing at least one '.' character
  - [x] 3.2. Implement Validator::IsValidPort() for both string and int overloads, validating range [1, 65535]
  - [x] 3.3. Implement Validator::IsWithinLength() for field length validation against maximum character limits
- [x] 4. Base64 Encoding Utility
  - [x] 4.1. Implement Base64Encode() function using standard Base64 alphabet (A-Z, a-z, 0-9, +, /) with = padding
- [x] 5. Email Parser
  - [x] 5.1. Implement EmailParser::Parse() to extract From, To, Subject, Date headers and body from raw email text, separating headers from body at the first blank line (CRLFCRLF)
  - [x] 5.2. Implement EmailParser::Format() to construct a properly formatted email message with headers and body for SMTP DATA transmission
  - [x] 5.3. Handle parse errors gracefully by setting parse_error flag and preserving raw_content for fallback display when headers are malformed or missing
- [x] 6. SMTP_Client Implementation
  - [x] 6.1. Implement SMTP_Client constructor accepting Socket_Manager reference, and SendEmail() method orchestrating the full SMTP session lifecycle
  - [x] 6.2. Implement DoEhloHelo() sending EHLO command first; if server responds with error, fall back to HELO command
  - [x] 6.3. Implement DoAuth() sending AUTH LOGIN followed by Base64-encoded username and password
  - [x] 6.4. Implement DoMailFrom() and DoRcptTo() formatting and sending MAIL FROM and RCPT TO commands
  - [x] 6.5. Implement DoData() with email formatting via EmailParser::Format(), dot-stuffing via DotStuff(), and CRLF.CRLF termination
  - [x] 6.6. Implement DoQuit() sending QUIT command to end the SMTP session
  - [x] 6.7. Implement ParseResponseCode() extracting 3-digit numeric code from SMTP response lines
  - [x] 6.8. Implement RetryOnTransient() retrying a command up to 2 additional times when server returns 4xx response
  - [x] 6.9. Implement DotStuff() prepending an extra period to any body line that begins with a period character
- [x] 7. POP3_Client Implementation
  - [x] 7.1. Implement POP3_Client constructor and Connect() method with server greeting wait (10s timeout), USER and PASS command authentication
  - [x] 7.2. Implement Stat() issuing STAT command and parsing response into message count and total mailbox size
  - [x] 7.3. Implement List() issuing LIST command and parsing multi-line response into a vector of MessageInfo structs
  - [x] 7.4. Implement Retrieve() issuing RETR command and reading the full multi-line message content until dot-termination
  - [x] 7.5. Implement GetUidl() issuing UIDL command for a specific message number and extracting the unique identifier
  - [x] 7.6. Implement Delete() issuing DELE command with message number to mark for deletion
  - [x] 7.7. Implement Quit() issuing QUIT command to commit pending deletions and end the POP3 session
  - [x] 7.8. Implement ReadMultiLine() helper reading response lines until a line containing only period followed by CRLF is detected
  - [x] 7.9. Implement IsOk() and ExtractErrorText() for parsing +OK and -ERR POP3 responses
- [x] 8. Email_Store Implementation (MySQL)
  - [x] 8.1. Implement Email_Store::Connect() using mysql_init() and mysql_real_connect() with connection parameters
  - [x] 8.2. Implement Email_Store::IsConnected() and Email_Store::Disconnect() for connection state management and resource cleanup
  - [x] 8.3. Implement Email_Store::StoreEmail() with parameterized INSERT query and duplicate UID detection via UidExists() check before insert
  - [x] 8.4. Implement Email_Store::LoadAllEmails() executing SELECT query ordered by date DESC and mapping results to StoredEmail vector
  - [x] 8.5. Implement Email_Store::DeleteEmail() executing DELETE WHERE uid = ? to remove a specific email record
  - [x] 8.6. Implement Email_Store::UidExists() executing SELECT COUNT(*) WHERE uid = ? for duplicate detection
  - [x] 8.7. Implement Email_Store::SaveConfig() and Email_Store::LoadConfig() using INSERT ON DUPLICATE KEY UPDATE for account settings persistence
- [x] 9. GUI Main Window
  - [x] 9.1. Create MainWindow class with Qt layout: left panel (QListWidget for email list), right panel (QTextEdit for email content), toolbar with Compose/Receive/Delete buttons, and QStatusBar
  - [x] 9.2. Implement email list widget displaying sender, subject, and date columns sorted by date descending with selection handling
  - [x] 9.3. Implement email content display showing From, To, Subject, Date headers and message body in distinct labeled sections
  - [x] 9.4. Implement status bar updates showing operation state (idle, sending, receiving, deleting, success, failed)
  - [x] 9.5. Implement startup logic: connect to Email_Store, load all emails into list; display error dialog if database is unavailable
- [x] 10. Email Composer Dialog
  - [x] 10.1. Create ComposeDialog with QLineEdit for To (maxLength 320) and Subject (maxLength 255), QTextEdit for Body (maxLength 10000), and Send/Cancel buttons
  - [x] 10.2. Implement send button handler: validate email address via Validator::IsValidEmail(), display error if invalid or empty, prevent send if validation fails
  - [x] 10.3. Integrate with SMTP_Client: on valid submit, invoke SendEmail() on a background QThread and report result to MainWindow status bar via signal
- [x] 11. Settings Dialog
  - [x] 11.1. Create SettingsDialog with labeled QLineEdit fields for SMTP server, SMTP port, POP3 server, POP3 port, email address, username, and password (QLineEdit::Password echo mode)
  - [x] 11.2. Implement port validation on save using Validator::IsValidPort() with error message for invalid input preventing save
  - [x] 11.3. Implement save button persisting settings via Email_Store::SaveConfig() and dialog open loading via Email_Store::LoadConfig()
  - [x] 11.4. Implement pre-operation configuration check: before send verify SMTP fields present, before receive verify POP3 fields present; display error listing missing fields
- [x] 12. Receive Email Integration
  - [x] 12.1. Implement receive button handler: launch QThread, connect POP3_Client, iterate messages calling GetUidl() and checking UidExists() for deduplication
  - [x] 12.2. For each new message (UID not in database): call Retrieve(), parse with EmailParser::Parse(), store via Email_Store::StoreEmail(); skip and count failures
  - [x] 12.3. On thread completion: emit signal to refresh email list in MainWindow, show success count and failure count in status bar
  - [x] 12.4. Handle errors gracefully: connection failure, authentication failure, timeout — display error in status bar without crashing the application
- [x] 13. Delete Email Integration
  - [x] 13.1. Implement delete button handler: verify email selected (show error if not), connect to POP3 server on background thread, find message by matching UID via UIDL iteration
  - [x] 13.2. Issue DELE command for the matched message, then QUIT to commit deletion; on successful QUIT remove from Email_Store and GUI list
  - [x] 13.3. Handle DELE failure (-ERR response): retain local record, display error in status bar
  - [x] 13.4. Handle edge cases: no email selected shows error; POP3 connection failure shows error; message UID not found on server shows warning
- [x] 14. Threading and GUI Responsiveness
  - [x] 14.1. Implement NetworkWorker QObject subclass that runs send/receive/delete operations on QThread with signals for progress and completion
  - [x] 14.2. Disable action buttons (Send, Receive, Delete) while a network operation is active; re-enable on completion
  - [x] 14.3. Implement proper thread cleanup: wait for active QThread to finish on application quit before destroying resources

## Task Dependency Graph

```json
{
  "waves": [
    {"tasks": [1], "description": "Project setup and build system"},
    {"tasks": [2, 3, 4, 5, 8], "description": "Core components: network, validation, encoding, parser, database"},
    {"tasks": [6, 7], "description": "Protocol clients: SMTP and POP3"},
    {"tasks": [9], "description": "GUI main window"},
    {"tasks": [10, 11, 12, 13], "description": "Feature integration: compose, settings, receive, delete"},
    {"tasks": [14], "description": "Threading and responsiveness"}
  ],
  "dependencies": {
    "2": [1],
    "3": [1],
    "4": [1],
    "5": [1],
    "8": [1],
    "6": [2, 4, 5],
    "7": [2],
    "9": [8, 5],
    "10": [6, 3, 9],
    "11": [8, 3, 9],
    "12": [7, 8, 5, 9],
    "13": [7, 8, 9],
    "14": [10, 11, 12, 13]
  }
}
```

## Notes

- All network operations (SMTP send, POP3 receive, POP3 delete) must run on background threads to maintain GUI responsiveness.
- The MySQL C connector (libmysqlclient) is used directly; no ORM or abstraction layer.
- The GUI framework is Qt5 Widgets for cross-platform compatibility on Windows with native look.
- Socket operations use non-blocking mode with select() for timeout enforcement.
- The project targets Windows with MSVC or MinGW compiler toolchain.
