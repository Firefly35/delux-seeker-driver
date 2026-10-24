#pragma once

#include <map>
#include <string>
#include <vector>

// Localization through the standard Apple catalogs:
// <directory>/<language>.lproj/Localizable.strings. English is the reference
// language and the fallback. To be used from the main thread only.
namespace i18n {

// Directory holding the .lproj folders. By default: the app bundle's
// resources, otherwise next to the executable (locales/, then
// ../share/seekerd/locales for an installed seekerd).
void set_directory(const std::string& directory);
std::string directory();

// Language code ("en", "fr"). By default: the SEEKERD_LANG environment
// variable if it names an available language, otherwise the first match in
// the user's system preferences, otherwise English.
void set_language(const std::string& language);
std::string language();

std::vector<std::string> available_languages();

// Raw catalog of a language (key → translation), empty if absent.
std::map<std::string, std::string> catalog(const std::string& language);

// Translation of `key` in the current language, with the positional
// placeholders %1$@, %2$@… replaced by `args` and %% by %. Falls back to
// English, then to the key followed by its arguments ("key: a, b").
std::string text(const std::string& key,
                 const std::vector<std::string>& args = {});

}  // namespace i18n
