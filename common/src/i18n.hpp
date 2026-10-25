#pragma once

#include <functional>
#include <map>
#include <string>
#include <vector>

// Localization through the standard Apple catalog format, read portably:
// <directory>/<language>.lproj/*.strings. Several directories are merged in
// order (the shared catalogs, then the platform's). English is the reference
// language and the fallback. To be used from one thread only.
namespace i18n {

// Directories holding the .lproj folders; set by each host at startup.
void set_directories(std::vector<std::string> directories);
const std::vector<std::string>& directories();

// The user's preferred languages, most preferred first ("fr-FR", "en"…).
// Default: the POSIX environment (LANGUAGE, then LC_ALL, LC_MESSAGES, LANG).
using LanguagesProvider = std::function<std::vector<std::string>()>;
void set_preferred_languages(LanguagesProvider provider);

// Language code ("en", "fr"). By default: the SEEKERD_LANG environment
// variable if it names an available language, otherwise the first match of
// the preferred languages, otherwise English.
void set_language(const std::string& language);
std::string language();

std::vector<std::string> available_languages();

// Merged catalog of a language (key → translation), empty if absent.
std::map<std::string, std::string> catalog(const std::string& language);

// Translation of `key` in the current language, with the positional
// placeholders %1$@, %2$@… replaced by `args` and %% by %. Falls back to
// English, then to the key followed by its arguments ("key: a, b").
std::string text(const std::string& key,
                 const std::vector<std::string>& args = {});

// Building blocks, exposed for tests.
// Entries of a .strings file; on a syntax error, `error` gets a message with
// the line number and the entries read so far are returned.
std::map<std::string, std::string> parse_strings(const std::string& content,
                                                 std::string* error);
// First available language matching the preferences ("fr-FR" → "fr"), or ""
// if none matches.
std::string match_language(const std::vector<std::string>& preferred,
                           const std::vector<std::string>& available);
// POSIX locale environment as language tags ("fr_FR.UTF-8" → "fr-FR").
std::vector<std::string> posix_languages();

}  // namespace i18n
