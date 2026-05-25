#include <gtest/gtest.h>
#include "validator.h"

// --- IsValidEmail tests ---

TEST(ValidatorIsValidEmail, AcceptsSimpleValidEmail) {
    EXPECT_TRUE(Validator::IsValidEmail("user@example.com"));
}

TEST(ValidatorIsValidEmail, AcceptsLocalPartWithDots) {
    EXPECT_TRUE(Validator::IsValidEmail("first.last@domain.org"));
}

TEST(ValidatorIsValidEmail, AcceptsSubdomain) {
    EXPECT_TRUE(Validator::IsValidEmail("user@mail.example.co.uk"));
}

TEST(ValidatorIsValidEmail, RejectsEmptyString) {
    EXPECT_FALSE(Validator::IsValidEmail(""));
}

TEST(ValidatorIsValidEmail, RejectsNoAtCharacter) {
    EXPECT_FALSE(Validator::IsValidEmail("userdomain.com"));
}

TEST(ValidatorIsValidEmail, RejectsMultipleAtCharacters) {
    EXPECT_FALSE(Validator::IsValidEmail("user@@domain.com"));
    EXPECT_FALSE(Validator::IsValidEmail("us@er@domain.com"));
}

TEST(ValidatorIsValidEmail, RejectsEmptyLocalPart) {
    EXPECT_FALSE(Validator::IsValidEmail("@domain.com"));
}

TEST(ValidatorIsValidEmail, RejectsEmptyDomain) {
    EXPECT_FALSE(Validator::IsValidEmail("user@"));
}

TEST(ValidatorIsValidEmail, RejectsDomainWithoutDot) {
    EXPECT_FALSE(Validator::IsValidEmail("user@localhost"));
}

TEST(ValidatorIsValidEmail, AcceptsDomainWithSingleDot) {
    EXPECT_TRUE(Validator::IsValidEmail("a@b.c"));
}

TEST(ValidatorIsValidEmail, RejectsOnlyAtCharacter) {
    EXPECT_FALSE(Validator::IsValidEmail("@"));
}

// --- IsValidPort(int) tests ---

TEST(ValidatorIsValidPortInt, AcceptsMinPort) {
    EXPECT_TRUE(Validator::IsValidPort(1));
}

TEST(ValidatorIsValidPortInt, AcceptsMaxPort) {
    EXPECT_TRUE(Validator::IsValidPort(65535));
}

TEST(ValidatorIsValidPortInt, AcceptsMidRangePort) {
    EXPECT_TRUE(Validator::IsValidPort(8080));
}

TEST(ValidatorIsValidPortInt, RejectsZero) {
    EXPECT_FALSE(Validator::IsValidPort(0));
}

TEST(ValidatorIsValidPortInt, RejectsNegative) {
    EXPECT_FALSE(Validator::IsValidPort(-1));
}

TEST(ValidatorIsValidPortInt, RejectsAboveMax) {
    EXPECT_FALSE(Validator::IsValidPort(65536));
}

TEST(ValidatorIsValidPortInt, RejectsLargeNumber) {
    EXPECT_FALSE(Validator::IsValidPort(100000));
}

// --- IsValidPort(string) tests ---

TEST(ValidatorIsValidPortString, AcceptsValidPortString) {
    EXPECT_TRUE(Validator::IsValidPort(std::string("80")));
}

TEST(ValidatorIsValidPortString, AcceptsMinPortString) {
    EXPECT_TRUE(Validator::IsValidPort(std::string("1")));
}

TEST(ValidatorIsValidPortString, AcceptsMaxPortString) {
    EXPECT_TRUE(Validator::IsValidPort(std::string("65535")));
}

TEST(ValidatorIsValidPortString, RejectsEmptyString) {
    EXPECT_FALSE(Validator::IsValidPort(std::string("")));
}

TEST(ValidatorIsValidPortString, RejectsNonNumeric) {
    EXPECT_FALSE(Validator::IsValidPort(std::string("abc")));
}

TEST(ValidatorIsValidPortString, RejectsLeadingLetters) {
    EXPECT_FALSE(Validator::IsValidPort(std::string("a80")));
}

TEST(ValidatorIsValidPortString, RejectsTrailingLetters) {
    EXPECT_FALSE(Validator::IsValidPort(std::string("80a")));
}

TEST(ValidatorIsValidPortString, RejectsZeroString) {
    EXPECT_FALSE(Validator::IsValidPort(std::string("0")));
}

TEST(ValidatorIsValidPortString, RejectsAboveMaxString) {
    EXPECT_FALSE(Validator::IsValidPort(std::string("65536")));
}

TEST(ValidatorIsValidPortString, RejectsNegativeString) {
    EXPECT_FALSE(Validator::IsValidPort(std::string("-1")));
}

TEST(ValidatorIsValidPortString, RejectsStringWithSpaces) {
    EXPECT_FALSE(Validator::IsValidPort(std::string(" 80")));
    EXPECT_FALSE(Validator::IsValidPort(std::string("80 ")));
}

TEST(ValidatorIsValidPortString, RejectsOverflowString) {
    EXPECT_FALSE(Validator::IsValidPort(std::string("999999")));
}

// --- IsWithinLength tests ---

TEST(ValidatorIsWithinLength, AcceptsEmptyStringWithZeroMax) {
    EXPECT_TRUE(Validator::IsWithinLength("", 0));
}

TEST(ValidatorIsWithinLength, AcceptsEmptyStringWithNonZeroMax) {
    EXPECT_TRUE(Validator::IsWithinLength("", 100));
}

TEST(ValidatorIsWithinLength, AcceptsStringAtExactMax) {
    EXPECT_TRUE(Validator::IsWithinLength("hello", 5));
}

TEST(ValidatorIsWithinLength, AcceptsStringBelowMax) {
    EXPECT_TRUE(Validator::IsWithinLength("hi", 10));
}

TEST(ValidatorIsWithinLength, RejectsStringExceedingMax) {
    EXPECT_FALSE(Validator::IsWithinLength("hello", 4));
}

TEST(ValidatorIsWithinLength, RejectsNonEmptyStringWithZeroMax) {
    EXPECT_FALSE(Validator::IsWithinLength("a", 0));
}

TEST(ValidatorIsWithinLength, AcceptsToFieldAtMaxLength320) {
    std::string to_field(320, 'x');
    EXPECT_TRUE(Validator::IsWithinLength(to_field, 320));
}

TEST(ValidatorIsWithinLength, RejectsToFieldExceedingMaxLength320) {
    std::string to_field(321, 'x');
    EXPECT_FALSE(Validator::IsWithinLength(to_field, 320));
}

TEST(ValidatorIsWithinLength, AcceptsSubjectAtMaxLength255) {
    std::string subject(255, 'A');
    EXPECT_TRUE(Validator::IsWithinLength(subject, 255));
}

TEST(ValidatorIsWithinLength, RejectsBodyExceedingMaxLength10000) {
    std::string body(10001, 'B');
    EXPECT_FALSE(Validator::IsWithinLength(body, 10000));
}
