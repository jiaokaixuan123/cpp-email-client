#ifndef BASE64_H
#define BASE64_H

#include <string>

// Encodes the input string using standard Base64 encoding.
// Uses the standard alphabet (A-Z, a-z, 0-9, +, /) with '=' padding.
// Used for SMTP AUTH LOGIN credential encoding.
std::string Base64Encode(const std::string& input);

#endif // BASE64_H
