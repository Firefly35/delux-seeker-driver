// Portable i18n tests: the .strings reader, substitution, fallbacks,
// language matching and the merging of several catalog directories. The
// reader replaced Foundation's parser: a misread escape or a silently
// skipped entry would only show as a wrong or missing message, in one
// language, on one path.

#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <string>

#include "../src/i18n.hpp"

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

namespace fs = std::filesystem;

void write(const fs::path& path, const std::string& text) {
  fs::create_directories(path.parent_path());
  std::ofstream(path, std::ios::binary) << text;
}

void test_parser() {
  std::string error;
  const auto entries = i18n::parse_strings(
      "/* block\n   comment */\n"
      "// line comment\n"
      "\"plain\" = \"value\";\n"
      "\"escapes\" = \"a\\\"b\\\\c\\nd\\te\";\n"
      "\"unicode\" = \"caf\\U00e9 \\u2192 \\UD83D\\UDE00\";\n"
      "\"utf8\"=\"déjà « vu »\";   \"same_line\" = \"ok\";\n"
      "\"multi\" = \"line one\nline two\";\n",
      &error);
  CHECK(error.empty());
  CHECK(entries.size() == 6);
  CHECK_TEXT(entries.at("plain"), "value");
  CHECK_TEXT(entries.at("escapes"), "a\"b\\c\nd\te");
  CHECK_TEXT(entries.at("unicode"), "café → 😀");
  CHECK_TEXT(entries.at("utf8"), "déjà « vu »");
  CHECK_TEXT(entries.at("same_line"), "ok");
  CHECK_TEXT(entries.at("multi"), "line one\nline two");

  // Syntax errors are reported with their line, never skipped silently.
  error.clear();
  const auto partial = i18n::parse_strings(
      "\"a\" = \"1\";\n\n\"b\" = \"2\"\n\"c\" = \"3\";\n", &error);
  CHECK_TEXT(error, "syntax error at line 3");
  CHECK(partial.size() == 1 && partial.count("a"));
  error.clear();
  i18n::parse_strings("\"a\" = \"never closed;\n", &error);
  CHECK(!error.empty());
}

void test_language_matching() {
  const std::vector<std::string> available = {"en", "fr", "pt-BR"};
  CHECK_TEXT(i18n::match_language({"fr-FR", "en"}, available), "fr");
  CHECK_TEXT(i18n::match_language({"de-DE", "en-FR"}, available), "en");
  CHECK_TEXT(i18n::match_language({"pt_BR"}, available), "pt-BR");
  CHECK_TEXT(i18n::match_language({"de", "it"}, available), "");

  // Start from a clean slate: an inherited LC_ALL or LC_MESSAGES (the GitHub
  // macOS runner sets one) would take precedence over LANG.
  for (const char* name : {"LANGUAGE", "LC_ALL", "LC_MESSAGES", "LANG"}) unsetenv(name);
  setenv("LANGUAGE", "fr:en", 1);
  setenv("LANG", "de_DE.UTF-8", 1);
  CHECK(i18n::posix_languages() == (std::vector<std::string>{"fr", "en", "de_DE"}));
  unsetenv("LANGUAGE");
  setenv("LC_ALL", "fr_FR.UTF-8@euro", 1);
  CHECK(i18n::posix_languages() == std::vector<std::string>{"fr_FR"});
  setenv("LC_ALL", "C", 1);
  CHECK(i18n::posix_languages().empty());
  unsetenv("LC_ALL");
  unsetenv("LANG");
}

void test_catalogs_and_fallbacks() {
  const fs::path root = fs::temp_directory_path() / "seekerd_i18n_core_test";
  fs::remove_all(root);
  // Shared directory, then the platform's: merged in this order.
  write(root / "shared/en.lproj/Common.strings",
        "\"t.order\" = \"%1$@ then %2$@\";\n"
        "\"t.percent\" = \"100%% %1$@\";\n"
        "\"t.missing_arg\" = \"%1$@ and %2$@\";\n"
        "\"t.only_en\" = \"english only\";\n"
        "\"t.overridden\" = \"shared\";\n");
  write(root / "shared/fr.lproj/Common.strings",
        "\"t.order\" = \"%2$@ puis %1$@\";\n"
        "\"t.percent\" = \"100 %% %1$@\";\n"
        "\"t.missing_arg\" = \"%1$@ et %2$@\";\n"
        "\"t.overridden\" = \"partagé\";\n");
  write(root / "platform/fr.lproj/Localizable.strings",
        "\"t.platform\" = \"plateforme\";\n"
        "\"t.overridden\" = \"plateforme\";\n");
  i18n::set_directories({(root / "shared").string(), (root / "platform").string()});

  CHECK(i18n::available_languages() == (std::vector<std::string>{"en", "fr"}));
  i18n::set_language("fr");
  CHECK_TEXT(i18n::text("t.order", {"A", "B"}), "B puis A");  // reordered
  CHECK_TEXT(i18n::text("t.percent", {"sûr"}), "100 % sûr");
  CHECK_TEXT(i18n::text("t.missing_arg", {"A"}), "A et %2$@");  // left visible
  CHECK_TEXT(i18n::text("t.platform"), "plateforme");            // merged
  CHECK_TEXT(i18n::text("t.overridden"), "plateforme");          // later wins
  CHECK_TEXT(i18n::text("t.only_en"), "english only");           // English
  CHECK_TEXT(i18n::text("no.such.key"), "no.such.key");
  CHECK_TEXT(i18n::text("no.such.key", {"a", "b"}), "no.such.key: a, b");

  // SEEKERD_LANG first, then the preferred languages, then English.
  i18n::set_preferred_languages([] { return std::vector<std::string>{"fr-CA"}; });
  setenv("SEEKERD_LANG", "en", 1);
  i18n::set_language("");
  CHECK_TEXT(i18n::language(), "en");
  setenv("SEEKERD_LANG", "xx", 1);
  i18n::set_language("");
  CHECK_TEXT(i18n::language(), "fr");
  unsetenv("SEEKERD_LANG");
  i18n::set_preferred_languages([] { return std::vector<std::string>{"de"}; });
  i18n::set_language("");
  CHECK_TEXT(i18n::language(), "en");

  fs::remove_all(root);
}

}  // namespace

int main() {
  test_parser();
  test_language_matching();
  test_catalogs_and_fallbacks();
  if (failures) {
    std::printf("%d failure(s)\n", failures);
    return 1;
  }
  std::printf("test_i18n_core: OK\n");
  return 0;
}
