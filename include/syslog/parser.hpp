#pragma once

#include <chrono>
#include <cstddef>
#include <string>
#include <string_view>
#include <variant>

namespace syslog {

enum class Severity { trace, debug, info, warn, error, fatal };

using Timestamp = std::chrono::sys_time<std::chrono::milliseconds>;

// One log record. Owns its text, so it can outlive the line it came from.
struct Event {
  std::size_t line_number;
  Timestamp timestamp;  // UTC
  Severity severity;
  std::string source;
  std::string message;
};

enum class ParseErrorCode {
  blank_line,
  invalid_timestamp,
  missing_severity,
  unknown_severity,
  missing_source,
  missing_message,
};

struct ParseError {
  std::size_t line_number;
  ParseErrorCode code;
};

using ParseResult = std::variant<Event, ParseError>;

// Parses one line of the format described in docs/LOG_FORMAT.md. Malformed
// input is expected in real logs, so it is returned as a ParseError rather than
// thrown. `line_number` is copied into the result to trace it back to the file.
[[nodiscard]] ParseResult parse_line(std::string_view line, std::size_t line_number);

[[nodiscard]] std::string_view to_string(Severity severity);
[[nodiscard]] std::string_view to_string(ParseErrorCode code);

}  // namespace syslog
