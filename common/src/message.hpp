#pragma once

#include <optional>
#include <stdexcept>
#include <string>
#include <vector>

// A translatable message: a catalog key and its positional arguments, which
// fill the %1$@, %2$@… placeholders of the translation. The core never
// builds sentences; the hosts render messages through i18n (localized.hpp).
struct Message {
  std::string key;
  std::vector<std::string> args;
};

// Config error. `line` is 0 when the error is not tied to a line, `path` is
// empty when parsing text that does not come from a file. what() returns
// the message key, for debugging only.
class ConfigError : public std::runtime_error {
 public:
  explicit ConfigError(Message error_message, int error_line = 0,
                       std::string error_path = "")
      : std::runtime_error(error_message.key),
        message(std::move(error_message)),
        line(error_line),
        path(std::move(error_path)) {}

  Message message;
  int line;
  std::string path;
};

// Error of the config file as handled by the panel: an I/O failure, or a
// config the parser rejected (`cause` then holds the parser's error).
struct StoreError {
  Message message;
  std::optional<ConfigError> cause;
};
