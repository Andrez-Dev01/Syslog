#include "syslog/parser.hpp"

#include <gtest/gtest.h>

#include <chrono>
#include <string>
#include <string_view>
#include <variant>

namespace syslog {
namespace {

using namespace std::chrono_literals;

constexpr std::chrono::sys_days kDay{std::chrono::year{2026} / 10 / 19};

Event expect_event(std::string_view line) {
  auto result = parse_line(line, 1);
  if (const auto* error = std::get_if<ParseError>(&result)) {
    ADD_FAILURE() << "'" << line << "' failed: " << to_string(error->code);
    return {};
  }
  return std::get<Event>(std::move(result));
}

void expect_error(std::string_view line, ParseErrorCode expected) {
  const auto result = parse_line(line, 1);
  const auto* error = std::get_if<ParseError>(&result);
  ASSERT_NE(error, nullptr) << "'" << line << "' parsed but should have failed";
  EXPECT_EQ(error->code, expected) << "'" << line << "' gave: " << to_string(error->code);
}

Event event_at(std::string_view timestamp) {
  return expect_event(std::string{timestamp} + " INFO app ok");
}

void expect_bad_timestamp(std::string_view timestamp) {
  expect_error(std::string{timestamp} + " INFO app ok", ParseErrorCode::invalid_timestamp);
}

TEST(ParseLine, ReadsEveryField) {
  const auto event = expect_event("2026-10-19T10:14:24Z ERROR db connection failed");
  EXPECT_EQ(event.timestamp, kDay + 10h + 14min + 24s);
  EXPECT_EQ(event.severity, Severity::error);
  EXPECT_EQ(event.source, "db");
  EXPECT_EQ(event.message, "connection failed");
}

TEST(ParseLine, KeepsLineNumberOnSuccessAndFailure) {
  const auto good = parse_line("2026-10-19T10:14:24Z INFO app ok", 42);
  const auto bad = parse_line("nonsense", 43);
  ASSERT_TRUE(std::holds_alternative<Event>(good));
  ASSERT_TRUE(std::holds_alternative<ParseError>(bad));
  EXPECT_EQ(std::get<Event>(good).line_number, 42u);
  EXPECT_EQ(std::get<ParseError>(bad).line_number, 43u);
}

TEST(ParseLine, AcceptsExtraSpacesAndTabsBetweenFields) {
  const auto event = expect_event("  2026-10-19T10:14:26Z\tWARN  payments \t timed out");
  EXPECT_EQ(event.severity, Severity::warn);
  EXPECT_EQ(event.source, "payments");
  EXPECT_EQ(event.message, "timed out");
}

TEST(ParseLine, PreservesSpacingInsideMessage) {
  EXPECT_EQ(expect_event("2026-10-19T10:14:24Z INFO app a  b\tc ").message, "a  b\tc ");
}

TEST(ParseLine, StripsWindowsLineEnding) {
  EXPECT_EQ(expect_event("2026-10-19T10:14:24Z INFO app ok\r").message, "ok");
  expect_error("\r", ParseErrorCode::blank_line);
}

TEST(ParseLine, KeepsNonAsciiAndNulBytesInMessage) {
  const std::string message{"caf\xC3\xA9 \xFF\0 end", 11};
  EXPECT_EQ(expect_event("2026-10-19T10:14:24Z INFO app " + message).message, message);
}

TEST(ParseLine, ReadsEverySeverity) {
  for (const auto severity : {Severity::trace, Severity::debug, Severity::info, Severity::warn,
                              Severity::error, Severity::fatal}) {
    const auto line = "2026-10-19T10:14:24Z " + std::string{to_string(severity)} + " app ok";
    EXPECT_EQ(expect_event(line).severity, severity);
  }
}

TEST(ParseLine, RejectsUnknownSeverity) {
  for (const auto* severity : {"error", "WARNING", "INFOO", "INF", "[INFO]"}) {
    expect_error("2026-10-19T10:14:24Z " + std::string{severity} + " app ok",
                 ParseErrorCode::unknown_severity);
  }
}

TEST(ParseLine, ReportsBlankLine) {
  expect_error("", ParseErrorCode::blank_line);
  expect_error(" \t ", ParseErrorCode::blank_line);
}

TEST(ParseLine, ReportsFirstMissingField) {
  expect_error("2026-10-19T10:14:24Z", ParseErrorCode::missing_severity);
  expect_error("2026-10-19T10:14:24Z INFO", ParseErrorCode::missing_source);
  expect_error("2026-10-19T10:14:24Z INFO app", ParseErrorCode::missing_message);
  expect_error("2026-10-19T10:14:24Z INFO app  ", ParseErrorCode::missing_message);
}

TEST(ParseTimestamp, ReadsFractionalSeconds) {
  const auto base = kDay + 10h + 14min + 24s;
  EXPECT_EQ(event_at("2026-10-19T10:14:24.5Z").timestamp, base + 500ms);
  EXPECT_EQ(event_at("2026-10-19T10:14:24.05Z").timestamp, base + 50ms);
  EXPECT_EQ(event_at("2026-10-19T10:14:24.123Z").timestamp, base + 123ms);
}

TEST(ParseTimestamp, TruncatesBelowMilliseconds) {
  EXPECT_EQ(event_at("2026-10-19T10:14:24.123999999Z").timestamp,
            kDay + 10h + 14min + 24s + 123ms);
}

TEST(ParseTimestamp, ValidatesCalendarDates) {
  EXPECT_EQ(event_at("2024-02-29T00:00:00Z").timestamp,
            std::chrono::sys_days{std::chrono::year{2024} / 2 / 29});
  expect_bad_timestamp("2026-02-29T00:00:00Z");
  expect_bad_timestamp("2026-04-31T00:00:00Z");
  expect_bad_timestamp("2026-13-01T00:00:00Z");
  expect_bad_timestamp("2026-00-10T00:00:00Z");
}

TEST(ParseTimestamp, ValidatesTimeOfDay) {
  event_at("2026-10-19T23:59:59Z");
  expect_bad_timestamp("2026-10-19T24:00:00Z");
  expect_bad_timestamp("2026-10-19T10:60:00Z");
  expect_bad_timestamp("2026-10-19T10:14:60Z");
}

TEST(ParseTimestamp, RejectsOtherShapes) {
  for (const auto* timestamp : {
           "hello",
           "2026-10-19",
           "2026-10-19T10:14:24",        // no zone
           "2026-10-19T10:14:24+00:00",  // offset instead of Z
           "2026-10-19t10:14:24z",
           "2026-10-19T10:14:24Zjunk",
           "2026-10-19T10:14:24.Z",
           "2026-10-19T10:14:24.1234567890Z",
           "26-10-19T10:14:24Z",
           "2026-1-19T10:14:24Z",
           "-026-10-19T10:14:24Z",
           "2026/10/19T10:14:24Z",
       }) {
    expect_bad_timestamp(timestamp);
  }
}

}  // namespace
}  // namespace syslog
