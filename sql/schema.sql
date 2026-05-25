CREATE DATABASE IF NOT EXISTS email_system;

USE email_system;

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
