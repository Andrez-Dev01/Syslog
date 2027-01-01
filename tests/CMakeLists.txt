include(FetchContent)
FetchContent_Declare(
  googletest
  URL https://github.com/google/googletest/releases/download/v1.17.0/googletest-1.17.0.tar.gz
  URL_HASH SHA256=65fab701d9829d38cb77c14acdc431d2108bfdbf8979e40eb8ae567edf10b27c
  DOWNLOAD_EXTRACT_TIMESTAMP OFF
)
set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)

add_executable(parser_test parser_test.cpp)
target_link_libraries(parser_test PRIVATE syslog_parser syslog_warnings GTest::gtest_main)

include(GoogleTest)
gtest_discover_tests(parser_test)

add_test(NAME syslogctl_version COMMAND syslogctl --version)
set_tests_properties(syslogctl_version PROPERTIES
  PASS_REGULAR_EXPRESSION "^syslogctl ${PROJECT_VERSION}")
