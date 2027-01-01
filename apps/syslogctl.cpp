#include <iostream>
#include <string_view>

namespace {

constexpr std::string_view kUsage =
    "Usage: syslogctl [--help | --version]\n"
    "\n"
    "Log analysis commands are not implemented yet.\n";

}  // namespace

int main(int argc, char* argv[]) {
  const std::string_view argument = argc == 2 ? argv[1] : "";

  if (argument == "--version") {
    std::cout << "syslogctl " << SYSLOG_VERSION << '\n';
    return 0;
  }
  if (argument == "--help") {
    std::cout << kUsage;
    return 0;
  }
  std::cerr << kUsage;
  return 2;
}
