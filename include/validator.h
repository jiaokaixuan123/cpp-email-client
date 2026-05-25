#ifndef VALIDATOR_H
#define VALIDATOR_H

#include <string>
#include <cstddef>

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

#endif // VALIDATOR_H
