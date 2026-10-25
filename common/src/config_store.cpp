#include "config_store.hpp"

#include <sys/stat.h>

#include <cerrno>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <sstream>

namespace {

// Missing = empty text; unreadable = error.
std::optional<StoreError> read_file(const std::string& path,
                                    std::string& text) {
  struct stat info;
  if (stat(path.c_str(), &info) != 0 && errno == ENOENT) {
    text.clear();
    return std::nullopt;
  }
  std::ifstream file(path, std::ios::binary);
  if (!file) return StoreError{{"store.read_failed", {path}}, std::nullopt};
  std::ostringstream content;
  content << file.rdbuf();
  text = content.str();
  return std::nullopt;
}

std::optional<StoreError> write_atomically(const std::string& path,
                                           const std::string& text) {
  const auto slash = path.rfind('/');
  if (slash != std::string::npos && slash > 0)
    mkdir(path.substr(0, slash).c_str(), 0755);  // EEXIST expected
  const std::string temp = path + ".tmp";
  {
    std::ofstream file(temp, std::ios::binary | std::ios::trunc);
    if (!file) return StoreError{{"store.write_failed", {temp}}, std::nullopt};
    file << text;
    if (!file.flush())
      return StoreError{{"store.write_incomplete", {temp}}, std::nullopt};
  }
  if (std::rename(temp.c_str(), path.c_str()) != 0) {
    std::remove(temp.c_str());
    return StoreError{{"store.replace_failed", {path, std::strerror(errno)}},
                      std::nullopt};
  }
  return std::nullopt;
}

std::optional<int64_t> button_for(const std::string& key) {
  if (key == "middle") return 2;
  if (key == "button4") return 3;
  if (key == "button5") return 4;
  return std::nullopt;
}

}  // namespace

ConfigStore::ConfigStore(std::string path, KeyResolver resolve_key,
                         std::function<void()> on_saved)
    : path_(std::move(path)),
      resolve_key_(std::move(resolve_key)),
      on_saved_(std::move(on_saved)) {}

std::optional<StoreError> ConfigStore::load() {
  config_ = Config{};
  std::string text;
  if (auto error = read_file(path_, text)) return error;
  try {
    std::istringstream input(text);
    config_ = parse_config(input, resolve_key_);
  } catch (const ConfigError& error) {
    return StoreError{{"store.invalid", {}}, error};
  }
  return std::nullopt;
}

std::optional<std::string> ConfigStore::spec_for(const std::string& key) const {
  if (auto button = button_for(key)) {
    const auto it = config_.buttons.find(*button);
    if (it == config_.buttons.end()) return std::nullopt;
    return it->second.description;
  }
  if (key == "wheel_left" && config_.wheel_left)
    return config_.wheel_left->description;
  if (key == "wheel_right" && config_.wheel_right)
    return config_.wheel_right->description;
  return std::nullopt;
}

std::optional<StoreError> ConfigStore::apply(const ConfigChange& change) {
  std::string text;
  if (auto error = read_file(path_, text)) return error;

  const std::string updated = update_config_text(text, {change});
  Config parsed;
  try {
    std::istringstream input(updated);
    parsed = parse_config(input, resolve_key_);
  } catch (const ConfigError& error) {
    return StoreError{{"store.rejected", {}}, error};
  }

  if (auto error = write_atomically(path_, updated)) return error;
  config_ = std::move(parsed);
  if (on_saved_) on_saved_();
  return std::nullopt;
}
