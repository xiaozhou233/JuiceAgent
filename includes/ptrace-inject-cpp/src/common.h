#pragma once

#include <algorithm>
#include <cerrno>
#include <cctype>
#include <cstdint>
#include <cstring>
#include <sstream>
#include <stdexcept>
#include <string>

#include "ptrace_inject.h"

// ---------------------------------------------------------------------------
// Logging
// ---------------------------------------------------------------------------

// Internal representation of ptrace_inject_options.
struct LogSink {
  ptrace_inject_log_fn fn = nullptr;
  void* user_data = nullptr;
};

// All of these do nothing when `sink` is null or `sink->fn` is null.
inline void log_message(const LogSink* sink, int level,
                        const std::string& message) {
  if (sink != nullptr && sink->fn != nullptr) {
    sink->fn(level, message.c_str(), sink->user_data);
  }
}

inline void log_debug(const LogSink* sink, const std::string& message) {
  log_message(sink, PTRACE_INJECT_LOG_DEBUG, message);
}

inline void log_info(const LogSink* sink, const std::string& message) {
  log_message(sink, PTRACE_INJECT_LOG_INFO, message);
}

inline void log_warn(const LogSink* sink, const std::string& message) {
  log_message(sink, PTRACE_INJECT_LOG_WARN, message);
}

// ---------------------------------------------------------------------------
// Small helpers
// ---------------------------------------------------------------------------

// Throw std::runtime_error with strerror(errno) appended.
[[noreturn]] inline void throw_errno(const std::string& what) {
  const int err = errno;
  throw std::runtime_error(what + ": " + std::strerror(err));
}

inline bool all_digits(const std::string& text) {
  return !text.empty() &&
         std::all_of(text.begin(), text.end(), [](unsigned char c) {
           return std::isdigit(c) != 0;
         });
}

// Remove the " (deleted)" suffix that /proc/<pid>/maps adds to unlinked files.
inline std::string strip_deleted(std::string path) {
  static const std::string suffix = " (deleted)";
  if (path.size() > suffix.size() &&
      path.compare(path.size() - suffix.size(), suffix.size(), suffix) == 0) {
    path.resize(path.size() - suffix.size());
  }
  return path;
}

inline std::string trim(std::string text) {
  const auto begin = text.find_first_not_of(" \t\r\n");
  if (begin == std::string::npos) {
    return {};
  }
  const auto end = text.find_last_not_of(" \t\r\n");
  return text.substr(begin, end - begin + 1);
}

inline std::string hex_string(std::uint64_t value) {
  std::ostringstream out;
  out << std::hex << value;
  return out.str();
}
