#include "syslog/parser.hpp"

#include <array>
#include <optional>
#include <utility>

namespace syslog {
namespace {

constexpr std::string_view kWhitespace = " \t";

constexpr std::array<std::pair<std::string_view, Severity>, 6> kSeverities{{
    {"TRACE", Severity::trace},
    {"DEBUG", Severity::debug},
    {"INFO", Severity::info},
    {"WARN", Severity::warn},
    {"ERROR", Severity::error},
    {"FATAL", Severity::fatal},
}};

// std::isdigit depends on the locale and is undefined for negative chars.
constexpr bool is_digit(char c) { return c >= '0' && c <= '9'; }

void skip_whitespace(std::string_view& text) {
  const auto start = text.find_first_not_of(kWhitespace);
  text.remove_prefix(start == std::string_view::npos ? text.size() : start);
}

// Removes the next whitespace-delimited field from `text` and returns it.
// Returns an empty view when nothing is left.
std::string_view take_field(std::string_view& text) {
  skip_whitespace(text);
  const auto field = text.substr(0, text.find_first_of(kWhitespace));
  text.remove_prefix(field.size());
  return field;
}

// Removes exactly `count` digits from the front of `text`.
std::optional<int> take_digits(std::string_view& text, std::size_t count) {
  if (text.size() < count) return std::nullopt;
  int value = 0;
  for (const char c : text.substr(0, count)) {
    if (!is_digit(c)) return std::nullopt;
    value = value * 10 + (c - '0');
  }
  text.remove_prefix(count);
  return value;
}

bool take_char(std::string_view& text, char expected) {
  if (!text.starts_with(expected)) return false;
  text.remove_prefix(1);
  return true;
}

// Parses ".d" to ".ddddddddd". Digits past the third are checked, then dropped.
std::optional<std::chrono::milliseconds> take_fraction(std::string_view& text) {
  if (!take_char(text, '.')) return std::chrono::milliseconds{0};

  std::size_t digits = 0;
  int value = 0;
  while (digits < text.size() && is_digit(text[digits])) {
    if (digits < 3) value = value * 10 + (text[digits] - '0');
    ++digits;
  }
  if (digits == 0 || digits > 9) return std::nullopt;
  for (std::size_t i = digits; i < 3; ++i) value *= 10;

  text.remove_prefix(digits);
  return std::chrono::milliseconds{value};
}

std::optional<Timestamp> parse_timestamp(std::string_view text) {
  // Each step runs only if the one before it succeeded.
  std::optional<int> year, month, day, hour, minute, second;
  std::optional<std::chrono::milliseconds> fraction;
  const bool matches =
      (year = take_digits(text, 4)) && take_char(text, '-') &&
      (month = take_digits(text, 2)) && take_char(text, '-') &&
      (day = take_digits(text, 2)) && take_char(text, 'T') &&
      (hour = take_digits(text, 2)) && take_char(text, ':') &&
      (minute = take_digits(text, 2)) && take_char(text, ':') &&
      (second = take_digits(text, 2)) && (fraction = take_fraction(text)) &&
      take_char(text, 'Z') && text.empty();
  if (!matches) return std::nullopt;

  const std::chrono::year_month_day date{
      std::chrono::year{*year},
      std::chrono::month{static_cast<unsigned>(*month)},
      std::chrono::day{static_cast<unsigned>(*day)}};
  // ok() knows month lengths and leap years, so it rejects dates like Feb 30.
  if (!date.ok() || *hour > 23 || *minute > 59 || *second > 59) return std::nullopt;

  return std::chrono::sys_days{date} + std::chrono::hours{*hour} +
         std::chrono::minutes{*minute} + std::chrono::seconds{*second} + *fraction;
}

std::optional<Severity> parse_severity(std::string_view text) {
  for (const auto& [name, severity] : kSeverities) {
    if (name == text) return severity;
  }
  return std::nullopt;
}

}  // namespace

ParseResult parse_line(std::string_view line, std::size_t line_number) {
  const auto fail = [line_number](ParseErrorCode code) {
    return ParseError{line_number, code};
  };

  // Files with Windows line endings leave a '\r' behind after splitting on '\n'.
  if (line.ends_with('\r')) line.remove_suffix(1);

  const auto timestamp_text = take_field(line);
  if (timestamp_text.empty()) return fail(ParseErrorCode::blank_line);
  const auto timestamp = parse_timestamp(timestamp_text);
  if (!timestamp) return fail(ParseErrorCode::invalid_timestamp);

  const auto severity_text = take_field(line);
  if (severity_text.empty()) return fail(ParseErrorCode::missing_severity);
  const auto severity = parse_severity(severity_text);
  if (!severity) return fail(ParseErrorCode::unknown_severity);

  const auto source = take_field(line);
  if (source.empty()) return fail(ParseErrorCode::missing_source);

  skip_whitespace(line);
  if (line.empty()) return fail(ParseErrorCode::missing_message);

  return Event{line_number, *timestamp, *severity, std::string{source}, std::string{line}};
}

std::string_view to_string(Severity severity) {
  for (const auto& [name, value] : kSeverities) {
    if (value == severity) return name;
  }
  return "UNKNOWN";
}

std::string_view to_string(ParseErrorCode code) {
  switch (code) {
    case ParseErrorCode::blank_line: return "blank line";
    case ParseErrorCode::invalid_timestamp: return "invalid timestamp";
    case ParseErrorCode::missing_severity: return "missing severity";
    case ParseErrorCode::unknown_severity: return "unknown severity";
    case ParseErrorCode::missing_source: return "missing source";
    case ParseErrorCode::missing_message: return "missing message";
  }
  return "unknown error";
}

}  // namespace syslog
