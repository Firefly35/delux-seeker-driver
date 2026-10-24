#include "localized.hpp"

#include <cstdio>

#include "i18n.hpp"

std::string localized(const Message& message) {
  return i18n::text(message.key, message.args);
}

std::string localized(const ConfigError& error) {
  std::string text = localized(error.message);
  if (error.line > 0)
    text = i18n::text("error.at_line", {std::to_string(error.line), text});
  if (!error.path.empty())
    text = i18n::text("error.in_file", {error.path, text});
  return text;
}

std::string localized(const StoreError& error) {
  std::vector<std::string> args = error.message.args;
  if (error.cause) args.push_back(localized(*error.cause));
  return i18n::text(error.message.key, args);
}

void log_line(const std::string& key, const std::vector<std::string>& args) {
  std::fprintf(stderr, "%s\n", i18n::text(key, args).c_str());
}
