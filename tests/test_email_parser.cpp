#include <gtest/gtest.h>
#include "email_parser.h"

// --- Parse: basic email with all headers and body ---

TEST(EmailParserParse, ExtractsAllHeadersAndBody) {
    std::string raw =
        "From: sender@example.com\r\n"
        "To: recipient@example.com\r\n"
        "Subject: Test Email\r\n"
        "Date: Mon, 1 Jan 2024 12:00:00 +0000\r\n"
        "\r\n"
        "Hello, this is the body.";

    ParsedEmail result = EmailParser::Parse(raw);

    EXPECT_EQ(result.from, "sender@example.com");
    EXPECT_EQ(result.to, "recipient@example.com");
    EXPECT_EQ(result.subject, "Test Email");
    EXPECT_EQ(result.date, "Mon, 1 Jan 2024 12:00:00 +0000");
    EXPECT_EQ(result.body, "Hello, this is the body.");
    EXPECT_EQ(result.raw_content, raw);
    EXPECT_FALSE(result.parse_error);
}

// --- Parse: case-insensitive header matching ---

TEST(EmailParserParse, HeaderMatchingIsCaseInsensitive) {
    std::string raw =
        "FROM: upper@test.com\r\n"
        "TO: dest@test.com\r\n"
        "SUBJECT: Upper Case Headers\r\n"
        "DATE: Tue, 2 Jan 2024 08:00:00 +0000\r\n"
        "\r\n"
        "Body text.";

    ParsedEmail result = EmailParser::Parse(raw);

    EXPECT_EQ(result.from, "upper@test.com");
    EXPECT_EQ(result.to, "dest@test.com");
    EXPECT_EQ(result.subject, "Upper Case Headers");
    EXPECT_EQ(result.date, "Tue, 2 Jan 2024 08:00:00 +0000");
    EXPECT_EQ(result.body, "Body text.");
}

// --- Parse: mixed case headers ---

TEST(EmailParserParse, MixedCaseHeaders) {
    std::string raw =
        "fRoM: mixed@case.com\r\n"
        "tO: other@case.com\r\n"
        "SuBjEcT: Mixed\r\n"
        "DaTe: Wed, 3 Jan 2024 10:00:00 +0000\r\n"
        "\r\n"
        "Content here.";

    ParsedEmail result = EmailParser::Parse(raw);

    EXPECT_EQ(result.from, "mixed@case.com");
    EXPECT_EQ(result.to, "other@case.com");
    EXPECT_EQ(result.subject, "Mixed");
    EXPECT_EQ(result.date, "Wed, 3 Jan 2024 10:00:00 +0000");
}

// --- Parse: trims leading whitespace from header values ---

TEST(EmailParserParse, TrimsLeadingWhitespaceFromValues) {
    std::string raw =
        "From:   spaced@test.com\r\n"
        "To:  dest@test.com\r\n"
        "Subject:   Spaced Subject\r\n"
        "Date:  Thu, 4 Jan 2024 14:00:00 +0000\r\n"
        "\r\n"
        "Body.";

    ParsedEmail result = EmailParser::Parse(raw);

    EXPECT_EQ(result.from, "spaced@test.com");
    EXPECT_EQ(result.to, "dest@test.com");
    EXPECT_EQ(result.subject, "Spaced Subject");
    EXPECT_EQ(result.date, "Thu, 4 Jan 2024 14:00:00 +0000");
}

// --- Parse: multiline body preserved ---

TEST(EmailParserParse, MultilineBodyPreserved) {
    std::string raw =
        "From: a@b.com\r\n"
        "To: c@d.com\r\n"
        "Subject: Multi\r\n"
        "Date: Fri, 5 Jan 2024 16:00:00 +0000\r\n"
        "\r\n"
        "Line 1\r\n"
        "Line 2\r\n"
        "Line 3";

    ParsedEmail result = EmailParser::Parse(raw);

    EXPECT_EQ(result.body, "Line 1\r\nLine 2\r\nLine 3");
}

// --- Parse: no body (headers only) ---

TEST(EmailParserParse, NoBody) {
    std::string raw =
        "From: a@b.com\r\n"
        "To: c@d.com\r\n"
        "Subject: No Body\r\n"
        "Date: Sat, 6 Jan 2024 18:00:00 +0000\r\n"
        "\r\n";

    ParsedEmail result = EmailParser::Parse(raw);

    EXPECT_EQ(result.from, "a@b.com");
    EXPECT_EQ(result.to, "c@d.com");
    EXPECT_EQ(result.subject, "No Body");
    EXPECT_EQ(result.body, "");
}

// --- Parse: no separator (entire content treated as headers) ---

TEST(EmailParserParse, NoSeparatorTreatsAllAsHeaders) {
    std::string raw =
        "From: a@b.com\r\n"
        "To: c@d.com\r\n"
        "Subject: No Sep";

    ParsedEmail result = EmailParser::Parse(raw);

    EXPECT_EQ(result.from, "a@b.com");
    EXPECT_EQ(result.to, "c@d.com");
    EXPECT_EQ(result.subject, "No Sep");
    EXPECT_EQ(result.body, "");
    // Date is missing, so parse_error should be true
    EXPECT_TRUE(result.parse_error);
    EXPECT_NE(result.parse_error_details.find("Date"), std::string::npos);
}

// --- Parse: empty input ---

TEST(EmailParserParse, EmptyInput) {
    ParsedEmail result = EmailParser::Parse("");

    EXPECT_EQ(result.from, "");
    EXPECT_EQ(result.to, "");
    EXPECT_EQ(result.subject, "");
    EXPECT_EQ(result.date, "");
    EXPECT_EQ(result.body, "");
    EXPECT_EQ(result.raw_content, "");
    EXPECT_TRUE(result.parse_error);
    EXPECT_NE(result.parse_error_details.find("From"), std::string::npos);
    EXPECT_NE(result.parse_error_details.find("To"), std::string::npos);
    EXPECT_NE(result.parse_error_details.find("Subject"), std::string::npos);
    EXPECT_NE(result.parse_error_details.find("Date"), std::string::npos);
}

// --- Parse: extra headers are ignored ---

TEST(EmailParserParse, ExtraHeadersIgnored) {
    std::string raw =
        "From: a@b.com\r\n"
        "To: c@d.com\r\n"
        "Subject: Test\r\n"
        "Date: Sun, 7 Jan 2024 20:00:00 +0000\r\n"
        "X-Custom-Header: some value\r\n"
        "Content-Type: text/plain\r\n"
        "\r\n"
        "Body content.";

    ParsedEmail result = EmailParser::Parse(raw);

    EXPECT_EQ(result.from, "a@b.com");
    EXPECT_EQ(result.to, "c@d.com");
    EXPECT_EQ(result.subject, "Test");
    EXPECT_EQ(result.date, "Sun, 7 Jan 2024 20:00:00 +0000");
    EXPECT_EQ(result.body, "Body content.");
}

// --- Parse: body contains CRLFCRLF (only first separator counts) ---

TEST(EmailParserParse, BodyContainsCRLFCRLF) {
    std::string raw =
        "From: a@b.com\r\n"
        "To: c@d.com\r\n"
        "Subject: Test\r\n"
        "Date: Mon, 8 Jan 2024 22:00:00 +0000\r\n"
        "\r\n"
        "First paragraph.\r\n"
        "\r\n"
        "Second paragraph.";

    ParsedEmail result = EmailParser::Parse(raw);

    EXPECT_EQ(result.body, "First paragraph.\r\n\r\nSecond paragraph.");
}

// --- Parse: preserves raw_content ---

TEST(EmailParserParse, PreservesRawContent) {
    std::string raw = "From: x@y.com\r\n\r\nHello";
    ParsedEmail result = EmailParser::Parse(raw);
    EXPECT_EQ(result.raw_content, raw);
}

// --- Format: constructs proper email with headers and body ---

TEST(EmailParserFormat, ConstructsProperHeaders) {
    std::string result = EmailParser::Format(
        "sender@example.com", "recipient@example.com",
        "Hello World", "This is the body.");

    // Verify headers are present with correct format
    EXPECT_NE(result.find("From: sender@example.com\r\n"), std::string::npos);
    EXPECT_NE(result.find("To: recipient@example.com\r\n"), std::string::npos);
    EXPECT_NE(result.find("Subject: Hello World\r\n"), std::string::npos);
    EXPECT_NE(result.find("Date: "), std::string::npos);
}

TEST(EmailParserFormat, HasBlankLineBetweenHeadersAndBody) {
    std::string result = EmailParser::Format(
        "a@b.com", "c@d.com", "Test", "Body content.");

    // Should have CRLFCRLF separating headers from body
    size_t sep_pos = result.find("\r\n\r\n");
    ASSERT_NE(sep_pos, std::string::npos);

    // Body follows the blank line separator
    std::string body_part = result.substr(sep_pos + 4);
    EXPECT_EQ(body_part, "Body content.");
}

TEST(EmailParserFormat, DateHeaderInRFC2822Format) {
    std::string result = EmailParser::Format(
        "a@b.com", "c@d.com", "Test", "Body");

    // Extract the Date header value
    size_t date_start = result.find("Date: ");
    ASSERT_NE(date_start, std::string::npos);
    date_start += 6;  // skip "Date: "
    size_t date_end = result.find("\r\n", date_start);
    ASSERT_NE(date_end, std::string::npos);
    std::string date_value = result.substr(date_start, date_end - date_start);

    // RFC 2822 date has format like "Mon, 01 Jan 2024 12:00:00 +0000"
    // Verify it ends with +0000 (UTC)
    EXPECT_NE(date_value.find("+0000"), std::string::npos);
    // Verify it has a comma (day-of-week separator)
    EXPECT_NE(date_value.find(','), std::string::npos);
}

TEST(EmailParserFormat, EmptySubjectAndBody) {
    std::string result = EmailParser::Format(
        "sender@test.com", "recipient@test.com", "", "");

    EXPECT_NE(result.find("From: sender@test.com\r\n"), std::string::npos);
    EXPECT_NE(result.find("To: recipient@test.com\r\n"), std::string::npos);
    EXPECT_NE(result.find("Subject: \r\n"), std::string::npos);

    // Body after separator should be empty
    size_t sep_pos = result.find("\r\n\r\n");
    ASSERT_NE(sep_pos, std::string::npos);
    std::string body_part = result.substr(sep_pos + 4);
    EXPECT_EQ(body_part, "");
}

TEST(EmailParserFormat, RoundTripWithParse) {
    std::string formatted = EmailParser::Format(
        "alice@example.com", "bob@example.com",
        "Round Trip Test", "Hello Bob!");

    // Parse the formatted message back
    ParsedEmail parsed = EmailParser::Parse(formatted);

    EXPECT_EQ(parsed.from, "alice@example.com");
    EXPECT_EQ(parsed.to, "bob@example.com");
    EXPECT_EQ(parsed.subject, "Round Trip Test");
    EXPECT_EQ(parsed.body, "Hello Bob!");
    // Date should be non-empty
    EXPECT_FALSE(parsed.date.empty());
}

TEST(EmailParserFormat, MultilineBody) {
    std::string result = EmailParser::Format(
        "a@b.com", "c@d.com", "Multi",
        "Line 1\r\nLine 2\r\nLine 3");

    size_t sep_pos = result.find("\r\n\r\n");
    ASSERT_NE(sep_pos, std::string::npos);
    std::string body_part = result.substr(sep_pos + 4);
    EXPECT_EQ(body_part, "Line 1\r\nLine 2\r\nLine 3");
}

TEST(EmailParserFormat, HeaderOrderIsFromToSubjectDate) {
    std::string result = EmailParser::Format(
        "from@test.com", "to@test.com", "Subject", "Body");

    size_t from_pos = result.find("From: ");
    size_t to_pos = result.find("To: ");
    size_t subject_pos = result.find("Subject: ");
    size_t date_pos = result.find("Date: ");

    // Verify correct ordering
    EXPECT_LT(from_pos, to_pos);
    EXPECT_LT(to_pos, subject_pos);
    EXPECT_LT(subject_pos, date_pos);
}

// --- Parse error handling: missing headers ---

TEST(EmailParserParse, MissingFromHeaderSetsParseError) {
    std::string raw =
        "To: recipient@example.com\r\n"
        "Subject: Test\r\n"
        "Date: Mon, 1 Jan 2024 12:00:00 +0000\r\n"
        "\r\n"
        "Body text.";

    ParsedEmail result = EmailParser::Parse(raw);

    EXPECT_TRUE(result.parse_error);
    EXPECT_NE(result.parse_error_details.find("From"), std::string::npos);
    // Successfully extracted fields should still be populated
    EXPECT_EQ(result.to, "recipient@example.com");
    EXPECT_EQ(result.subject, "Test");
    EXPECT_EQ(result.date, "Mon, 1 Jan 2024 12:00:00 +0000");
    EXPECT_EQ(result.body, "Body text.");
    EXPECT_EQ(result.raw_content, raw);
}

TEST(EmailParserParse, MissingMultipleHeadersSetsParseError) {
    std::string raw =
        "From: sender@example.com\r\n"
        "\r\n"
        "Body only with From.";

    ParsedEmail result = EmailParser::Parse(raw);

    EXPECT_TRUE(result.parse_error);
    EXPECT_NE(result.parse_error_details.find("To"), std::string::npos);
    EXPECT_NE(result.parse_error_details.find("Subject"), std::string::npos);
    EXPECT_NE(result.parse_error_details.find("Date"), std::string::npos);
    // From should NOT be in the missing list
    EXPECT_EQ(result.parse_error_details.find("From"), std::string::npos);
    // Successfully extracted field
    EXPECT_EQ(result.from, "sender@example.com");
    EXPECT_EQ(result.body, "Body only with From.");
}

TEST(EmailParserParse, AllHeadersPresentNoParseError) {
    std::string raw =
        "From: sender@example.com\r\n"
        "To: recipient@example.com\r\n"
        "Subject: Complete\r\n"
        "Date: Tue, 2 Jan 2024 10:00:00 +0000\r\n"
        "\r\n"
        "Complete email.";

    ParsedEmail result = EmailParser::Parse(raw);

    EXPECT_FALSE(result.parse_error);
    EXPECT_TRUE(result.parse_error_details.empty());
}

TEST(EmailParserParse, ParseErrorPreservesRawContent) {
    std::string raw = "garbage content with no valid headers\r\n\r\nsome body";

    ParsedEmail result = EmailParser::Parse(raw);

    EXPECT_TRUE(result.parse_error);
    EXPECT_EQ(result.raw_content, raw);
    EXPECT_EQ(result.body, "some body");
}

TEST(EmailParserParse, ParseErrorDetailsListsMissingHeaders) {
    std::string raw =
        "To: someone@example.com\r\n"
        "Date: Wed, 3 Jan 2024 14:00:00 +0000\r\n"
        "\r\n"
        "Partial headers.";

    ParsedEmail result = EmailParser::Parse(raw);

    EXPECT_TRUE(result.parse_error);
    // Should mention From and Subject as missing
    EXPECT_NE(result.parse_error_details.find("From"), std::string::npos);
    EXPECT_NE(result.parse_error_details.find("Subject"), std::string::npos);
    // Should NOT mention To or Date
    EXPECT_EQ(result.parse_error_details.find("To"), std::string::npos);
    EXPECT_EQ(result.parse_error_details.find("Date"), std::string::npos);
}
