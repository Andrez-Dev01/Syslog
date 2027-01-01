# SysLog

**Find the signal in your system logs.**

SysLog is a C++20 log analyzer for the command line. The goal is to take a noisy log file and show
which errors keep repeating, how often, and on which lines.

> **Status: early development.** The parser library works and is tested. The `syslogctl` program
> builds, but has no analysis commands yet.

## What it will do

Given [a log like this](examples/sample.log):

```text
2026-10-19T10:14:21Z INFO  auth login successful
2026-10-19T10:14:24Z ERROR db connection failed
2026-10-19T10:14:25Z ERROR db connection failed
2026-10-19T10:14:26Z WARN  payments request timed out
```

the target for v0.1 is:

```text
$ syslogctl analyze examples/sample.log
4 events, 0 malformed
ERROR 2   WARN 1   INFO 1

Top errors
  2x  db  connection failed   (lines 2, 3)
```

## Build and test

You need CMake 3.24+ and a C++20 compiler. CI covers GCC and Clang on Linux. The first configure
downloads GoogleTest.

```bash
git clone https://github.com/Andrez-Dev01/Syslog.git
cd Syslog
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
```

Add `-DSYSLOG_SANITIZE=ON` to the first `cmake` command to check for memory errors and undefined
behavior.

## Design

- **Bad lines are data, not exceptions.** `parse_line` returns either an `Event` or a `ParseError`
  with a line number and reason.
- **Every result points back to its line**, so a summary can be checked against the original log.
- **Local only.** SysLog never uploads your logs.

The exact rules are in [the log format](docs/LOG_FORMAT.md).

## Roadmap to v0.1

- [x] Project skeleton, tests and CI
- [x] Parse one documented log format
- [ ] `analyze`: read a file line by line and count events by severity
- [ ] Group repeated errors, ignoring details such as numbers and IDs
- [ ] Filter by severity, source and time
- [ ] JSON output

Ideas beyond v0.1, including a web dashboard and AI summaries, are in
[the long-term vision](docs/VISION.md).

## License

[MIT](LICENSE)
