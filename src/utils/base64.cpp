#include "base64.h"

#include <cstdint>

// Standard Base64 alphabet: A-Z, a-z, 0-9, +, /
static const char kBase64Chars[] =
    "ABCDEFGHIJKLMNOPQRSTUVWXYZ"
    "abcdefghijklmnopqrstuvwxyz"
    "0123456789+/";

std::string Base64Encode(const std::string& input) {
    std::string output;
    const size_t len = input.size();
    output.reserve(((len + 2) / 3) * 4);

    size_t i = 0;

    // Process input 3 bytes at a time, producing 4 Base64 characters
    while (i + 2 < len) {
        uint32_t triplet =
            (static_cast<uint8_t>(input[i]) << 16) |
            (static_cast<uint8_t>(input[i + 1]) << 8) |
            static_cast<uint8_t>(input[i + 2]);

        output += kBase64Chars[(triplet >> 18) & 0x3F];
        output += kBase64Chars[(triplet >> 12) & 0x3F];
        output += kBase64Chars[(triplet >> 6) & 0x3F];
        output += kBase64Chars[triplet & 0x3F];

        i += 3;
    }

    // Handle remainder (1 or 2 trailing bytes)
    if (i + 1 == len) {
        // 1 remaining byte -> 2 Base64 chars + 2 padding
        uint32_t val = static_cast<uint8_t>(input[i]) << 16;
        output += kBase64Chars[(val >> 18) & 0x3F];
        output += kBase64Chars[(val >> 12) & 0x3F];
        output += '=';
        output += '=';
    } else if (i + 2 == len) {
        // 2 remaining bytes -> 3 Base64 chars + 1 padding
        uint32_t val =
            (static_cast<uint8_t>(input[i]) << 16) |
            (static_cast<uint8_t>(input[i + 1]) << 8);
        output += kBase64Chars[(val >> 18) & 0x3F];
        output += kBase64Chars[(val >> 12) & 0x3F];
        output += kBase64Chars[(val >> 6) & 0x3F];
        output += '=';
    }

    return output;
}
