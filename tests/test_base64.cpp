#include <gtest/gtest.h>
#include "base64.h"

// Test empty input
TEST(Base64EncodeTest, EmptyInput) {
    EXPECT_EQ(Base64Encode(""), "");
}

// Test single character (1 byte remainder -> 2 chars + == padding)
TEST(Base64EncodeTest, SingleByte) {
    EXPECT_EQ(Base64Encode("M"), "TQ==");
}

// Test two characters (2 byte remainder -> 3 chars + = padding)
TEST(Base64EncodeTest, TwoBytes) {
    EXPECT_EQ(Base64Encode("Ma"), "TWE=");
}

// Test three characters (no padding needed)
TEST(Base64EncodeTest, ThreeBytes) {
    EXPECT_EQ(Base64Encode("Man"), "TWFu");
}

// Test standard known encodings used in SMTP AUTH LOGIN
TEST(Base64EncodeTest, UsernameEncoding) {
    EXPECT_EQ(Base64Encode("user@example.com"), "dXNlckBleGFtcGxlLmNvbQ==");
}

TEST(Base64EncodeTest, PasswordEncoding) {
    EXPECT_EQ(Base64Encode("password123"), "cGFzc3dvcmQxMjM=");
}

// Test well-known Base64 encoding: "Hello, World!"
TEST(Base64EncodeTest, HelloWorld) {
    EXPECT_EQ(Base64Encode("Hello, World!"), "SGVsbG8sIFdvcmxkIQ==");
}

// Test that output uses standard alphabet characters only
TEST(Base64EncodeTest, StandardAlphabet) {
    std::string result = Base64Encode("Test with special chars: +/=");
    for (char c : result) {
        bool valid = (c >= 'A' && c <= 'Z') ||
                     (c >= 'a' && c <= 'z') ||
                     (c >= '0' && c <= '9') ||
                     c == '+' || c == '/' || c == '=';
        EXPECT_TRUE(valid) << "Invalid character in Base64 output: " << c;
    }
}

// Test output length is always a multiple of 4
TEST(Base64EncodeTest, OutputLengthMultipleOfFour) {
    for (int len = 0; len <= 20; ++len) {
        std::string input(len, 'A');
        std::string output = Base64Encode(input);
        if (output.empty()) continue;
        EXPECT_EQ(output.size() % 4, 0u)
            << "Output length not multiple of 4 for input length " << len;
    }
}

// Test binary data (null bytes and high bytes)
TEST(Base64EncodeTest, BinaryData) {
    std::string input = {'\x00', '\x01', '\x02'};
    EXPECT_EQ(Base64Encode(input), "AAEC");
}

// Test all-0xFF bytes
TEST(Base64EncodeTest, AllHighBytes) {
    std::string input = {'\xFF', '\xFF', '\xFF'};
    EXPECT_EQ(Base64Encode(input), "////");
}
