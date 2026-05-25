#include "email_parser.h"
#include <algorithm>
#include <cctype>
#include <ctime>
#include <cstring>

// Helper: case-insensitive prefix check
static bool StartsWithIgnoreCase(const std::string& line, const std::string& prefix) {
    if (line.size() < prefix.size()) {
        return false;
    }
    for (size_t i = 0; i < prefix.size(); ++i) {
        if (std::tolower(static_cast<unsigned char>(line[i])) !=
            std::tolower(static_cast<unsigned char>(prefix[i]))) {
            return false;
        }
    }
    return true;
}

// Helper: trim leading whitespace from a string
static std::string TrimLeading(const std::string& str) {
    size_t start = 0;
    while (start < str.size() && std::isspace(static_cast<unsigned char>(str[start]))) {
        ++start;
    }
    return str.substr(start);
}

ParsedEmail EmailParser::Parse(const std::string& raw_email) {
    ParsedEmail result;
    result.raw_content = raw_email;
    result.parse_error = false;

    // Find the first blank line (CRLFCRLF) that separates headers from body
    std::string separator = "\r\n\r\n";
    size_t separator_pos = raw_email.find(separator);

    std::string header_section;
    if (separator_pos != std::string::npos) {
        header_section = raw_email.substr(0, separator_pos);
        result.body = raw_email.substr(separator_pos + separator.size());
    } else {
        // No blank line found — treat entire content as headers (no body)
        header_section = raw_email;
        result.body = "";
    }

    // Parse headers line by line (split on CRLF)
    std::string crlf = "\r\n";
    size_t pos = 0;
    while (pos < header_section.size()) {
        size_t line_end = header_section.find(crlf, pos);
        std::string line;
        if (line_end != std::string::npos) {
            line = header_section.substr(pos, line_end - pos);
            pos = line_end + crlf.size();
        } else {
            // Last line without trailing CRLF
            line = header_section.substr(pos);
            pos = header_section.size();
        }

        // Match known headers (case-insensitive prefix)
        if (StartsWithIgnoreCase(line, "from:")) {
            result.from = TrimLeading(line.substr(5));
        } else if (StartsWithIgnoreCase(line, "to:")) {
            result.to = TrimLeading(line.substr(3));
        } else if (StartsWithIgnoreCase(line, "subject:")) {
            result.subject = TrimLeading(line.substr(8));
        } else if (StartsWithIgnoreCase(line, "date:")) {
            result.date = TrimLeading(line.substr(5));
        }
    }

    // Check for missing required headers and set parse_error if any are empty
    std::string missing_headers;
    if (result.from.empty()) {
        if (!missing_headers.empty()) missing_headers += ", ";
        missing_headers += "From";
    }
    if (result.to.empty()) {
        if (!missing_headers.empty()) missing_headers += ", ";
        missing_headers += "To";
    }
    if (result.subject.empty()) {
        if (!missing_headers.empty()) missing_headers += ", ";
        missing_headers += "Subject";
    }
    if (result.date.empty()) {
        if (!missing_headers.empty()) missing_headers += ", ";
        missing_headers += "Date";
    }

    if (!missing_headers.empty()) {
        result.parse_error = true;
        result.parse_error_details = "Missing headers: " + missing_headers;
    }

    return result;
}

std::string EmailParser::Format(const std::string& from, const std::string& to,
                                const std::string& subject, const std::string& body) {
    // Build Date header in RFC 2822 format (e.g., "Mon, 01 Jan 2024 12:00:00 +0000")
    std::time_t now = std::time(nullptr);
    std::tm gmt;
    std::memset(&gmt, 0, sizeof(gmt));
#ifdef _WIN32
    gmtime_s(&gmt, &now);
#else
    gmtime_r(&now, &gmt);
#endif

    char date_buf[64];
    std::strftime(date_buf, sizeof(date_buf), "%a, %d %b %Y %H:%M:%S +0000", &gmt);

    // Construct the formatted email message
    std::string message;
    message += "From: " + from + "\r\n";
    message += "To: " + to + "\r\n";
    message += "Subject: " + subject + "\r\n";
    message += "Date: " + std::string(date_buf) + "\r\n";
    message += "\r\n";
    message += body;

    return message;
}
