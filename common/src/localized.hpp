#pragma once

#include <string>
#include <vector>

#include "message.hpp"

// Messages and errors rendered in the user's language (see i18n.hpp).
std::string localized(const Message& message);
std::string localized(const ConfigError& error);  // "path, line N: …"
std::string localized(const StoreError& error);   // cause rendered inside

// Writes the translation of `key` as one line on stderr (seekerd's log).
void log_line(const std::string& key, const std::vector<std::string>& args = {});
