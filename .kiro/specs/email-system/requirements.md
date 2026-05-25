# Requirements Document

## Introduction

This document specifies the requirements for an email system built as a course assignment demonstrating network programming knowledge. The system implements both SMTP and POP3 protocols using raw socket programming in C++ on Windows. It provides a graphical user interface for composing, sending, receiving, reading, and deleting emails, with MySQL for local storage.

## Glossary

- **SMTP_Client**: The component responsible for establishing TCP connections and communicating with SMTP servers to send emails using the SMTP protocol.
- **POP3_Client**: The component responsible for establishing TCP connections and communicating with POP3 servers to retrieve and manage emails using the POP3 protocol.
- **Socket_Manager**: The component responsible for creating, configuring, and managing raw TCP sockets on Windows using the Winsock API.
- **Email_Composer**: The GUI component that allows users to write new emails with recipient, subject, and body fields.
- **Email_Store**: The database component that persists emails locally using MySQL.
- **GUI**: The graphical user interface providing visual access to all email operations.
- **TCP_Connection**: A Transmission Control Protocol connection established via raw socket programming using the Winsock API.
- **SMTP**: Simple Mail Transfer Protocol, the standard protocol for sending emails (RFC 5321).
- **POP3**: Post Office Protocol version 3, the standard protocol for retrieving emails (RFC 1939).

## Requirements

### Requirement 1: TCP Socket Connection Management

**User Story:** As a developer, I want the system to establish TCP connections using raw Winsock sockets, so that the email protocols can communicate with mail servers without relying on high-level libraries.

#### Acceptance Criteria

1. WHEN a connection to a mail server is requested, THE Socket_Manager SHALL initialize the Winsock library (version 2.2) and create a TCP socket using the Winsock API.
2. WHEN a target server address and port are provided, THE Socket_Manager SHALL resolve the hostname and establish a TCP connection to the specified server within 10 seconds.
3. WHILE a TCP_Connection is active, THE Socket_Manager SHALL provide methods to send and receive data over the connection, with a per-operation timeout of 30 seconds.
4. WHEN a session is complete, THE Socket_Manager SHALL close the socket and release all associated Winsock resources.
5. IF a connection attempt fails or times out, THEN THE Socket_Manager SHALL return an error message that includes the Winsock error code and the target server address.
6. IF a send or receive operation fails while a TCP_Connection is active, THEN THE Socket_Manager SHALL close the socket and return an error message that includes the Winsock error code and the operation that failed.

### Requirement 2: SMTP Protocol Implementation

**User Story:** As a user, I want to send emails through an SMTP server, so that my composed messages are delivered to recipients.

#### Acceptance Criteria

1. WHEN a send operation is initiated, THE SMTP_Client SHALL establish a TCP_Connection to the SMTP server on the port specified in the user account configuration within 30 seconds.
2. WHEN connected to an SMTP server, THE SMTP_Client SHALL send the EHLO command and process the server's capability response; IF the server responds with an error to EHLO, THEN THE SMTP_Client SHALL fall back to sending the HELO command.
3. IF the server's EHLO response advertises AUTH capability or the user account configuration includes credentials, THEN THE SMTP_Client SHALL send AUTH LOGIN followed by the Base64-encoded username and password.
4. WHEN an email is ready to send, THE SMTP_Client SHALL issue MAIL FROM, RCPT TO, and DATA commands in the correct sequence as defined by RFC 5321.
5. WHEN the DATA command is accepted, THE SMTP_Client SHALL transmit the email headers (From, To, Subject, Date) and body, applying dot-stuffing to any body line that begins with a period, and terminating the message with a line containing only a period (CRLF.CRLF).
6. WHEN a send operation completes successfully, THE SMTP_Client SHALL issue the QUIT command to end the session.
7. IF the SMTP server returns a permanent error response code (5xx), THEN THE SMTP_Client SHALL parse the error code and return an error message indicating the failure reason to the user.
8. IF the SMTP server returns a transient error response code (4xx), THEN THE SMTP_Client SHALL retry the failed command up to 2 additional times before returning an error message indicating a temporary failure to the user.
9. IF the TCP_Connection cannot be established within 30 seconds or is lost during the SMTP session, THEN THE SMTP_Client SHALL abort the send operation and return an error message indicating a connection failure to the user.

### Requirement 3: POP3 Protocol Implementation

**User Story:** As a user, I want to retrieve emails from a POP3 server, so that I can read messages sent to my email account.

#### Acceptance Criteria

1. WHEN a receive operation is initiated, THE POP3_Client SHALL establish a TCP_Connection to the POP3 server on port 110 and wait up to 10 seconds for the server greeting (+OK response) before proceeding.
2. WHEN connected to a POP3 server and a +OK greeting is received, THE POP3_Client SHALL authenticate by sending USER and PASS commands with the configured credentials, waiting for a +OK response after each command before proceeding to the next.
3. WHEN authenticated, THE POP3_Client SHALL issue the STAT command to retrieve the number of messages and total mailbox size.
4. WHEN a message list is requested, THE POP3_Client SHALL issue the LIST command to retrieve individual message sizes.
5. WHEN a specific message is requested, THE POP3_Client SHALL issue the RETR command with the message number and receive the full message content by reading the multi-line response until the termination sequence (a line containing only a period followed by CRLF) is detected.
6. WHEN a message deletion is requested, THE POP3_Client SHALL issue the DELE command with the message number to mark it for deletion on the server.
7. WHEN the session ends, THE POP3_Client SHALL issue the QUIT command, at which point the server finalizes all DELE-marked deletions.
8. IF the POP3 server returns a -ERR response to any command, THEN THE POP3_Client SHALL return an error to the user indicating which command failed and the server-provided error text.
9. IF the POP3 server does not respond to a command within 30 seconds, THEN THE POP3_Client SHALL close the TCP_Connection and return a timeout error to the user.
10. IF the TCP_Connection drops unexpectedly during a POP3 session, THEN THE POP3_Client SHALL report a connection lost error to the user, and no messages SHALL be considered deleted (since QUIT was not issued to commit deletions).

### Requirement 4: Email Composition

**User Story:** As a user, I want to compose emails with recipient addresses, subject lines, and message bodies, so that I can prepare messages for sending.

#### Acceptance Criteria

1. THE Email_Composer SHALL provide input fields for To (recipient, maximum 320 characters), Subject (maximum 255 characters), and Body (maximum 10,000 characters).
2. WHEN the user submits a composed email for sending, THE Email_Composer SHALL validate that each recipient address conforms to the email format (local-part@domain) where local-part and domain are non-empty strings separated by exactly one "@" character and the domain contains at least one "." character.
3. WHEN the user submits a composed email with a valid recipient address, THE Email_Composer SHALL pass the recipient, subject, and body to the SMTP_Client for delivery, allowing subject and body to be empty.
4. IF the recipient address field is empty or contains an invalid address at the time of submission, THEN THE Email_Composer SHALL display an error message indicating the recipient address is missing or malformed, and prevent the send operation.
5. IF the user enters text exceeding the maximum length for any field, THEN THE Email_Composer SHALL prevent further input beyond the maximum character limit for that field.
6. THE Email_Composer SHALL accept only a single recipient address in the To field.

### Requirement 5: Email Reading and Display

**User Story:** As a user, I want to view received emails with their sender, subject, date, and body content, so that I can read my incoming messages.

#### Acceptance Criteria

1. WHEN emails are retrieved from the POP3 server or loaded from the Email_Store, THE GUI SHALL display a list of emails showing sender, subject, and date for each message, sorted by date in descending order (newest first).
2. WHEN a user selects an email from the list, THE GUI SHALL display the full email content including headers (From, To, Subject, Date) and the message body in a separate content area.
3. WHEN an email is retrieved or loaded, THE GUI SHALL parse the raw email message to extract header fields (From, To, Subject, Date) and body content, displaying them in distinct sections.
4. IF an email cannot be parsed due to malformed or missing headers, THEN THE GUI SHALL display the available raw content and indicate which header fields could not be extracted.
5. IF no emails are available to display, THEN THE GUI SHALL show an empty state message indicating that no messages are present.

### Requirement 6: Email Deletion

**User Story:** As a user, I want to delete emails I no longer need, so that I can manage my mailbox.

#### Acceptance Criteria

1. WHEN a user selects an email and initiates a delete operation, THE POP3_Client SHALL mark the selected message for deletion on the server using the DELE command.
2. WHEN the POP3_Client successfully issues the QUIT command after a DELE-marked session, THE Email_Store SHALL remove the corresponding local record from the database.
3. WHEN an email is successfully marked for deletion, THE GUI SHALL remove the email from the displayed list and display a status message indicating the email has been deleted.
4. IF the POP3 server returns a -ERR response to a DELE command, THEN THE POP3_Client SHALL retain the local record in the Email_Store and THE GUI SHALL display an error message indicating the deletion failed.

### Requirement 7: Local Email Storage

**User Story:** As a user, I want my emails stored locally in a database, so that I can access previously downloaded messages without reconnecting to the server.

#### Acceptance Criteria

1. WHEN emails are retrieved from the POP3 server, THE Email_Store SHALL persist each email with the following fields in the database: sender, recipient, subject (up to 998 characters), body, date, and unique message identifier as obtained from the POP3 UIDL command.
2. WHEN the application starts, THE GUI SHALL load and display previously stored emails from the Email_Store ordered by date descending (newest first) without requiring a server connection.
3. THE Email_Store SHALL use MySQL as the relational database backend.
4. THE Email_Store SHALL prevent duplicate emails by checking the unique message identifier (POP3 UIDL) before inserting a new record; IF a matching identifier already exists, THEN THE Email_Store SHALL skip the insert for that message.
5. IF the database connection is unavailable when the application starts, THEN THE GUI SHALL display an error message indicating the database cannot be reached and disable email operations that require database access.
6. IF a persist operation fails for an individual email during retrieval, THEN THE Email_Store SHALL skip the failed record, continue processing remaining emails, and report the number of emails that failed to store.

### Requirement 8: Graphical User Interface

**User Story:** As a user, I want a graphical interface for all email operations, so that I can interact with the email system visually rather than through a command line.

#### Acceptance Criteria

1. THE GUI SHALL provide a main window with distinct areas for the email list, email content display, and action buttons (Compose, Send, Receive, Delete).
2. WHEN the user clicks the Compose button, THE GUI SHALL open the Email_Composer view for writing a new email.
3. WHEN the user clicks the Send button with a composed email ready, THE GUI SHALL pass the email to the SMTP_Client for delivery and display the operation result in the status indicator.
4. WHEN the user clicks the Receive button, THE GUI SHALL trigger the POP3_Client to retrieve new emails and update the email list upon completion.
5. WHEN the user clicks the Delete button with an email selected, THE GUI SHALL initiate the deletion process for the selected email.
6. IF the user clicks the Delete or Send button with no email selected or no composed email ready, THEN THE GUI SHALL display an error message indicating that a selection or composed email is required and take no further action.
7. WHILE a network operation is in progress, THE GUI SHALL remain responsive to user input and display a status indicator showing the operation type (sending, receiving, or deleting) and whether it is in progress, succeeded, or failed.
8. THE GUI SHALL run on the Windows operating system using a native or cross-platform GUI framework compatible with C++.

### Requirement 9: User Account Configuration

**User Story:** As a user, I want to configure my email account settings, so that the system can connect to my mail servers.

#### Acceptance Criteria

1. THE GUI SHALL provide a settings view for entering SMTP server address (maximum 253 characters), SMTP port (1-65535), POP3 server address (maximum 253 characters), POP3 port (1-65535), email address (maximum 254 characters), username (maximum 128 characters), and password (maximum 128 characters), with the password field masked to hide input.
2. WHEN the user saves account settings, THE Email_Store SHALL persist the configuration for use across application sessions.
3. IF any of the required fields (SMTP server address, SMTP port, email address, username, and password) are missing when a send operation is initiated, OR any of the required fields (POP3 server address, POP3 port, username, and password) are missing when a receive operation is initiated, THEN THE GUI SHALL display an error message indicating which fields must be completed before the operation can proceed.
4. IF the user enters a non-numeric value or a number outside the range 1-65535 in a port field, THEN THE GUI SHALL display an error message indicating the valid port range and SHALL NOT save the settings until corrected.
