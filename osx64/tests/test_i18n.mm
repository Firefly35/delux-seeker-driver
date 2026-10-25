// macOS localization tests: real messages rendered from the shared and the
// macOS catalogs, and the macOS preferred-languages provider. Catalog
// consistency runs in test_catalogs, the reader and fallbacks in
// test_i18n_core (common/tests).

#include <cstdio>
#include <cstdlib>
#include <string>

#include "i18n.hpp"
#include "i18n_macos.hpp"
#include "localized.hpp"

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

void test_rendering() {
  i18n::set_directories({COMMON_DIR "/resources", SOURCE_DIR "/resources"});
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
  CHECK_TEXT(i18n::text("menu.view"), "View");

  // Unknown language: English.
  i18n::set_language("de");
  CHECK_TEXT(i18n::text("error.empty_combo"), "empty combination");
}

void test_macos_preferences() {
  // The macOS provider answers the system's preferred languages, whatever
  // they are on the machine running the test; with SEEKERD_LANG unset, the
  // chosen language must be one of the available ones.
  init_i18n_macos();
  i18n::set_directories({COMMON_DIR "/resources", SOURCE_DIR "/resources"});
  unsetenv("SEEKERD_LANG");
  i18n::set_language("");
  const auto chosen = i18n::language();
  CHECK(chosen == "en" || chosen == "fr");
}

}  // namespace

int main() {
  test_rendering();
  test_macos_preferences();
  if (failures) {
    std::printf("%d failure(s)\n", failures);
    return 1;
  }
  std::printf("test_i18n: OK\n");
  return 0;
}
