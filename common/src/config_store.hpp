#pragma once

#include <functional>
#include <optional>
#include <string>

#include "config.hpp"
#include "config_edit.hpp"

// The config file as seen by the panel. Every change re-reads the file (so
// as not to overwrite a manual edit made in the meantime), validates the
// result with seekerd's parser, then writes it atomically. An invalid result
// is never written.
class ConfigStore {
 public:
  ConfigStore(std::string path, KeyResolver resolve_key,
              std::function<void()> on_saved);

  // Re-reads the file; a missing file means an empty config. Returns the
  // error, if any (current values are then empty).
  std::optional<StoreError> load();

  // Current directive value ("system mission_control"), if mapped.
  // Keys: middle, button4, button5, wheel_left, wheel_right.
  std::optional<std::string> spec_for(const std::string& key) const;

  // nullopt = success; otherwise the error, and the file is untouched.
  std::optional<StoreError> apply(const ConfigChange& change);

  const std::string& path() const { return path_; }

 private:
  std::string path_;
  KeyResolver resolve_key_;
  std::function<void()> on_saved_;
  Config config_;
};
