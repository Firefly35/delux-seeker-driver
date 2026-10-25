#pragma once

#include <cctype>
#include <cstdint>
#include <map>
#include <optional>
#include <string>

// Deterministic KeyResolver for the core tests, with recognizable codes:
// a few named keys (1000+) and single letters or digits (2000 + character).
inline std::optional<uint32_t> fake_resolve(const std::string& name) {
  static const std::map<std::string, uint32_t> named = {
      {"space", 1000}, {"left", 1001}, {"right", 1002}, {"tab", 1003}};
  if (const auto it = named.find(name); it != named.end()) return it->second;
  if (name.size() == 1 && std::isalnum(static_cast<unsigned char>(name[0])))
    return 2000 + static_cast<uint32_t>(name[0]);
  return std::nullopt;
}
