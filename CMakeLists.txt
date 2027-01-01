cmake_minimum_required(VERSION 3.24)
project(SysLog VERSION 0.1.0 LANGUAGES CXX)

option(SYSLOG_BUILD_TESTS "Build the test suite" ${PROJECT_IS_TOP_LEVEL})
option(SYSLOG_SANITIZE "Enable AddressSanitizer and UndefinedBehaviorSanitizer" OFF)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

if(SYSLOG_SANITIZE)
  add_compile_options(-fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer)
  add_link_options(-fsanitize=address,undefined)
endif()

# Warnings for our own targets only, so dependencies are not affected.
add_library(syslog_warnings INTERFACE)
if(MSVC)
  target_compile_options(syslog_warnings INTERFACE /W4 /WX)
else()
  target_compile_options(syslog_warnings INTERFACE -Wall -Wextra -Wpedantic -Wshadow -Wconversion -Werror)
endif()

add_library(syslog_parser src/parser.cpp)
target_include_directories(syslog_parser PUBLIC include)
target_link_libraries(syslog_parser PRIVATE syslog_warnings)

add_executable(syslogctl apps/syslogctl.cpp)
target_compile_definitions(syslogctl PRIVATE SYSLOG_VERSION="${PROJECT_VERSION}")
target_link_libraries(syslogctl PRIVATE syslog_parser syslog_warnings)

if(SYSLOG_BUILD_TESTS)
  enable_testing()
  add_subdirectory(tests)
endif()
