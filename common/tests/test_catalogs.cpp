// Catalog consistency check, run by each platform on its own catalogs and
// sources:
//   test_catalogs --catalogs <dir>... --sources <dir>... --min-keys <n>
// The failure mode targeted is invisible at the desk: a translation missing
// in one language, a placeholder lost in translation, or a key used in the
// code but absent from the catalogs only shows up when that very path is hit
// in that very language. --min-keys guards against a scan that finds nothing
// and passes vacuously.

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <regex>
#include <set>
#include <string>
#include <vector>

#include "../src/i18n.hpp"

namespace fs = std::filesystem;

namespace {

int failures = 0;

void fail(const std::string& message) {
  std::printf("FAIL: %s\n", message.c_str());
  ++failures;
}

// Placeholders of a translation; "%?" stands for a malformed one.
std::multiset<std::string> placeholders(const std::string& text) {
  std::multiset<std::string> found;
  for (size_t i = 0; i < text.size(); ++i) {
    if (text[i] != '%') continue;
    if (i + 1 < text.size() && text[i + 1] == '%') {
      ++i;
      continue;
    }
    size_t j = i + 1;
    while (j < text.size() && std::isdigit(static_cast<unsigned char>(text[j]))) ++j;
    if (j > i + 1 && j + 1 < text.size() && text[j] == '$' && text[j + 1] == '@') {
      found.insert(text.substr(i, j + 2 - i));
      i = j + 1;
    } else {
      found.insert("%?");
    }
  }
  return found;
}

// Every catalog key written as a string literal in the sources.
std::set<std::string> keys_in_sources(const std::vector<std::string>& dirs) {
  const std::regex key_literal(
      R"re("((?:error|store|daemon|devices|preset|control|subtitle|artwork|view|panel|menu)\.[a-z0-9_.]+)")re");
  std::set<std::string> keys;
  for (const auto& dir : dirs) {
    for (const auto& entry : fs::directory_iterator(dir)) {
      const auto ext = entry.path().extension();
      if (ext != ".cpp" && ext != ".mm" && ext != ".hpp" && ext != ".h") continue;
      std::ifstream file(entry.path());
      const std::string code((std::istreambuf_iterator<char>(file)), {});
      for (std::sregex_iterator it(code.begin(), code.end(), key_literal), end;
           it != end; ++it)
        keys.insert((*it)[1]);
    }
  }
  return keys;
}

}  // namespace

int main(int argc, char** argv) {
  std::vector<std::string> catalogs, sources;
  size_t min_keys = 1;
  std::vector<std::string>* list = nullptr;
  for (int i = 1; i < argc; ++i) {
    if (!std::strcmp(argv[i], "--catalogs")) list = &catalogs;
    else if (!std::strcmp(argv[i], "--sources")) list = &sources;
    else if (!std::strcmp(argv[i], "--min-keys") && i + 1 < argc) min_keys = std::stoul(argv[++i]);
    else if (list) list->push_back(argv[i]);
  }
  if (catalogs.empty() || sources.empty()) {
    std::printf("usage: %s --catalogs <dir>... --sources <dir>... --min-keys <n>\n", argv[0]);
    return 2;
  }

  i18n::set_directories(catalogs);
  const auto languages = i18n::available_languages();
  if (languages.size() < 2) fail("fewer than two languages");
  const auto en = i18n::catalog("en");
  if (en.size() < min_keys) fail("English catalog smaller than --min-keys");

  for (const auto& language : languages) {
    if (language == "en") continue;
    const auto other = i18n::catalog(language);
    for (const auto& [key, text] : en) {
      const auto it = other.find(key);
      if (it == other.end()) {
        fail("\"" + key + "\" missing in " + language);
        continue;
      }
      if (placeholders(text) != placeholders(it->second))
        fail("placeholders differ for \"" + key + "\" (en: " + text + " / " +
             language + ": " + it->second + ")");
    }
    for (const auto& [key, text] : other)
      if (!en.count(key)) fail("\"" + key + "\" missing in en");
  }
  for (const auto& [key, text] : en)
    if (placeholders(text).count("%?")) fail("malformed placeholder in \"" + key + "\"");

  const auto used = keys_in_sources(sources);
  if (used.size() < min_keys) fail("source scan found fewer keys than --min-keys");
  for (const auto& key : used)
    if (!en.count(key)) fail("\"" + key + "\" used in the sources but absent from the catalogs");
  for (const auto& [key, text] : en)
    if (!used.count(key)) fail("\"" + key + "\" in the catalogs but never used");

  if (failures) {
    std::printf("%d failure(s)\n", failures);
    return 1;
  }
  std::printf("test_catalogs: OK (%zu keys, %zu languages)\n", en.size(), languages.size());
  return 0;
}
