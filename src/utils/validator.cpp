#include "validator.h"

#include <algorithm>
#include <stdexcept>
#include <string>

bool Validator::IsValidEmail(const std::string& address) {
    // Count '@' characters — must be exactly one
    auto at_count = std::count(address.begin(), address.end(), '@');
    if (at_count != 1) {
        return false;
    }

    // Find the position of '@'
    auto at_pos = address.find('@');

    // Local-part (before '@') must be non-empty
    if (at_pos == 0) {
        return false;
    }

    // Domain (after '@') must be non-empty and contain at least one '.'
    std::string domain = address.substr(at_pos + 1);
    if (domain.empty()) {
        return false;
    }

    if (domain.find('.') == std::string::npos) {
        return false;
    }

    return true;
}

bool Validator::IsValidPort(const std::string& port_str) {
    if (port_str.empty()) {
        return false;
    }

    // Reject strings with leading/trailing whitespace or non-digit characters
    for (char c : port_str) {
        if (c < '0' || c > '9') {
            return false;
        }
    }

    // Reject strings that are too long to be a valid port (more than 5 digits)
    if (port_str.size() > 5) {
        return false;
    }

    // Parse as integer
    int port;
    try {
        port = std::stoi(port_str);
    } catch (const std::out_of_range&) {
        return false;
    } catch (const std::invalid_argument&) {
        return false;
    }

    return IsValidPort(port);
}

bool Validator::IsValidPort(int port) {
    return port >= 1 && port <= 65535;
}

bool Validator::IsWithinLength(const std::string& value, size_t max_length) {
    return value.size() <= max_length;
}
