#ifndef EMAIL_PARSER_H
#define EMAIL_PARSER_H

#include <string>

struct ParsedEmail {
    std::string from;
    std::string to;
    std::string subject;
    std::string date;
    std::string body;
    std::string raw_content;       // preserved for fallback display
    bool parse_error;              // true if any header could not be extracted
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

#endif // EMAIL_PARSER_H
