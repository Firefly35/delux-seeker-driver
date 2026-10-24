#include "config_edit.hpp"

#include <set>

namespace {

std::string trim(const std::string& s) {
  const auto begin = s.find_first_not_of(" \t\r");
  if (begin == std::string::npos) return "";
  const auto end = s.find_last_not_of(" \t\r");
  return s.substr(begin, end - begin + 1);
}

// Canonical key of the line if it is an active directive, empty otherwise.
std::string directive_key(const std::string& line) {
  const std::string text = trim(line);
  if (text.empty() || text[0] == '#') return "";
  const auto equals = text.find('=');
  if (equals == std::string::npos) return "";
  return canonical_key(trim(text.substr(0, equals)));
}

}  // namespace

std::string canonical_key(const std::string& key) {
  if (key == "button3") return "middle";
  return key;
}

std::string update_config_text(const std::string& text,
                               const std::vector<ConfigChange>& changes) {
  std::vector<std::string> lines;
  size_t start = 0;
  while (start < text.size()) {
    const auto newline = text.find('\n', start);
    if (newline == std::string::npos) {
      lines.push_back(text.substr(start));
      break;
    }
    lines.push_back(text.substr(start, newline - start));
    start = newline + 1;
  }

  std::set<std::string> written;
  std::vector<std::string> output;
  for (const auto& line : lines) {
    const std::string key = directive_key(line);
    const ConfigChange* change = nullptr;
    for (const auto& c : changes)
      if (canonical_key(c.key) == key && !key.empty()) change = &c;
    if (!change) {
      output.push_back(line);
      continue;
    }
    if (!change->value || written.count(key)) continue;  // removal/duplicate
    output.push_back(canonical_key(change->key) + " = " + *change->value);
    written.insert(key);
  }

  for (const auto& change : changes) {
    const std::string key = canonical_key(change.key);
    if (change.value && !written.count(key)) {
      output.push_back(key + " = " + *change.value);
      written.insert(key);
    }
  }

  std::string result;
  for (const auto& line : output) result += line + "\n";
  return result;
}
