#pragma once

#include <optional>
#include <string>
#include <vector>

struct ConfigChange {
  std::string key;                   // canonical name: middle, button4…
  std::optional<std::string> value;  // nullopt = remove the directive
};

// Canonical name of a directive: "button3" is an alias of "middle".
std::string canonical_key(const std::string& key);

// Applies the changes to the config text, preserving everything else byte
// for byte: comments, blank lines, order, unrelated directives. An existing
// directive is replaced in place (any duplicates are removed); a missing
// directive is appended at the end.
std::string update_config_text(const std::string& text,
                               const std::vector<ConfigChange>& changes);
