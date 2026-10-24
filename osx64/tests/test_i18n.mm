// Localization tests. The failure mode targeted is invisible at the desk: a
// translation missing in one language, a placeholder lost in translation, or
// a key used in the code but absent from the catalogs only shows up when that
// very path is hit in that very language. So the catalogs are checked
// against each other and against every key literal found in the sources.

#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <regex>
#include <set>
#include <string>

#include "../src/i18n.hpp"
#include "../src/localized.hpp"

namespace {

int failures = 0;

#define CHECK(cond)                                                     \
  do {                                                                  \
    if (!(cond)) {                                                      \
      std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond);       \
      ++failures;                                                       \
    }                                                                   \
  } while (0)

#define CHECK_TEXT(actual, expected)                                    \
  do {                                                                  \
    const std::string a_ = (actual), e_ = (expected);                   \
    if (a_ != e_) {                                                     \
      std::printf("FAIL %s:%d\n  got:      %s\n  expected: %s\n",       \
                  __FILE__, __LINE__, a_.c_str(), e_.c_str());          \
      ++failures;                                                       \
    }                                                                   \
  } while (0)

const std::string kSourceDir = SOURCE_DIR;
const std::string kCatalogDir = kSourceDir + "/resources";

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
std::set<std::string> keys_in_sources() {
  const std::regex key_literal(
      R"re("((?:error|store|daemon|devices|preset|control|subtitle|artwork|view|panel|menu)\.[a-z0-9_.]+)")re");
  std::set<std::string> keys;
  for (const char* dir : {"src", "panel"}) {
    for (const auto& entry :
         std::filesystem::directory_iterator(kSourceDir + "/" + dir)) {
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

void test_catalogs_match() {
  i18n::set_directory(kCatalogDir);
  const auto en = i18n::catalog("en");
  const auto fr = i18n::catalog("fr");
  CHECK(en.size() >= 100);
  CHECK(i18n::available_languages() == (std::vector<std::string>{"en", "fr"}));
  for (const auto& [key, text] : en) {
    const auto it = fr.find(key);
    if (it == fr.end()) {
      std::printf("FAIL: \"%s\" missing in fr\n", key.c_str());
      ++failures;
      continue;
    }
    if (placeholders(text) != placeholders(it->second)) {
      std::printf("FAIL: placeholders differ for \"%s\"\n  en: %s\n  fr: %s\n",
                  key.c_str(), text.c_str(), it->second.c_str());
      ++failures;
    }
    if (placeholders(text).count("%?")) {
      std::printf("FAIL: malformed placeholder in \"%s\"\n", key.c_str());
      ++failures;
    }
  }
  for (const auto& [key, text] : fr)
    if (!en.count(key)) {
      std::printf("FAIL: \"%s\" missing in en\n", key.c_str());
      ++failures;
    }
}

void test_sources_match_catalog() {
  const auto en = i18n::catalog("en");
  const auto used = keys_in_sources();
  // A scan that finds nothing would pass vacuously.
  CHECK(used.size() >= 100);
  for (const auto& key : used)
    if (!en.count(key)) {
      std::printf("FAIL: \"%s\" used in the sources but absent from the "
                  "catalogs\n", key.c_str());
      ++failures;
    }
  for (const auto& [key, text] : en)
    if (!used.count(key)) {
      std::printf("FAIL: \"%s\" in the catalogs but never used\n", key.c_str());
      ++failures;
    }
}

void test_rendering() {
  i18n::set_directory(kCatalogDir);
  const ConfigError error({"error.unknown_button", {"buton4"}}, 2, "/x.conf");
  const StoreError rejected{{"store.rejected", {}},
                            ConfigError({"error.empty_combo", {}}, 3)};

  i18n::set_language("fr");
  CHECK_TEXT(localized(error), "/x.conf, ligne 2 : bouton inconnu « buton4 »");
  CHECK_TEXT(localized(rejected),
             "config refusée, rien n'a été écrit — ligne 3 : combinaison vide");
  CHECK_TEXT(i18n::text("panel.current_action", {"Muet"}), "Action actuelle : Muet");

  i18n::set_language("en");
  CHECK_TEXT(localized(error), "/x.conf, line 2: unknown button “buton4”");
  CHECK_TEXT(localized(rejected),
             "config rejected, nothing was written — line 3: empty combination");

  // Unknown language: English. Unknown key: the key itself.
  i18n::set_language("de");
  CHECK_TEXT(i18n::text("error.empty_combo"), "empty combination");
  CHECK_TEXT(i18n::text("no.such.key"), "no.such.key");
  CHECK_TEXT(i18n::text("no.such.key", {"a", "b"}), "no.such.key: a, b");
}

void test_substitution_and_fallback() {
  const auto dir = std::filesystem::temp_directory_path() / "seekerd_i18n_test";
  std::filesystem::remove_all(dir);
  std::filesystem::create_directories(dir / "en.lproj");
  std::filesystem::create_directories(dir / "fr.lproj");
  std::ofstream(dir / "en.lproj/Localizable.strings")
      << "\"t.order\" = \"%1$@ then %2$@\";\n"
         "\"t.percent\" = \"100%% %1$@\";\n"
         "\"t.missing_arg\" = \"%1$@ and %2$@\";\n"
         "\"t.only_en\" = \"english only\";\n";
  std::ofstream(dir / "fr.lproj/Localizable.strings")
      << "\"t.order\" = \"%2$@ puis %1$@\";\n"
         "\"t.percent\" = \"100 %% %1$@\";\n"
         "\"t.missing_arg\" = \"%1$@ et %2$@\";\n";
  i18n::set_directory(dir.string());
  i18n::set_language("fr");
  CHECK_TEXT(i18n::text("t.order", {"A", "B"}), "B puis A");  // reordered
  CHECK_TEXT(i18n::text("t.percent", {"sûr"}), "100 % sûr");
  CHECK_TEXT(i18n::text("t.missing_arg", {"A"}), "A et %2$@");  // left visible
  CHECK_TEXT(i18n::text("t.only_en"), "english only");  // English fallback
  std::filesystem::remove_all(dir);
}

void test_language_selection() {
  i18n::set_directory(kCatalogDir);
  setenv("SEEKERD_LANG", "fr", 1);
  i18n::set_language("");
  CHECK_TEXT(i18n::language(), "fr");
  setenv("SEEKERD_LANG", "en", 1);
  i18n::set_language("");
  CHECK_TEXT(i18n::language(), "en");
  // Unavailable language: the system preference decides, among those available.
  setenv("SEEKERD_LANG", "xx", 1);
  i18n::set_language("");
  const auto chosen = i18n::language();
  CHECK(chosen == "en" || chosen == "fr");
  unsetenv("SEEKERD_LANG");
}

}  // namespace

int main() {
  test_catalogs_match();
  test_sources_match_catalog();
  test_rendering();
  test_substitution_and_fallback();
  test_language_selection();
  if (failures) {
    std::printf("%d failure(s)\n", failures);
    return 1;
  }
  std::printf("test_i18n: OK (%zu keys)\n", i18n::catalog("en").size());
  return 0;
}
