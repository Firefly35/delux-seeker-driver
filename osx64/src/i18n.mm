#import "i18n.hpp"

#import <Foundation/Foundation.h>

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstdlib>

namespace {

struct State {
  std::string directory;
  bool directory_resolved = false;
  std::string language;
  std::map<std::string, std::map<std::string, std::string>> catalogs;
};

State& state() {
  static State instance;
  return instance;
}

NSString* ns(const std::string& s) {
  return [NSString stringWithUTF8String:s.c_str()];
}

bool has_catalogs(NSString* directory) {
  return [NSFileManager.defaultManager
      fileExistsAtPath:[directory
                           stringByAppendingPathComponent:
                               @"en.lproj/Localizable.strings"]];
}

std::string find_directory() {
  NSString* executable_dir =
      NSBundle.mainBundle.executablePath.stringByDeletingLastPathComponent;
  NSArray<NSString*>* candidates = @[
    NSBundle.mainBundle.resourcePath ?: @"",
    [executable_dir stringByAppendingPathComponent:@"locales"],
    [executable_dir stringByAppendingPathComponent:@"../share/seekerd/locales"],
  ];
  for (NSString* candidate in candidates)
    if (candidate.length && has_catalogs(candidate))
      return candidate.stringByStandardizingPath.UTF8String;
  // Without catalogs every message would show as its key: say it once.
  std::fprintf(stderr, "seekerd: localization catalogs not found, messages "
                       "are shown as keys\n");
  return "";
}

// Available language matching the user's preferences, English otherwise.
std::string preferred_language(const std::vector<std::string>& available) {
  if (const char* forced = std::getenv("SEEKERD_LANG"))
    if (std::find(available.begin(), available.end(), forced) != available.end())
      return forced;
  NSMutableArray<NSString*>* candidates = [NSMutableArray array];
  for (const auto& language : available) [candidates addObject:ns(language)];
  for (NSString* preferred in NSLocale.preferredLanguages) {
    NSArray<NSString*>* match =
        [NSBundle preferredLocalizationsFromArray:candidates
                                   forPreferences:@[ preferred ]];
    NSString* code = [NSLocale localeWithLocaleIdentifier:preferred].languageCode;
    if (match.count && [match.firstObject isEqualToString:code])
      return match.firstObject.UTF8String;
  }
  return "en";
}

std::map<std::string, std::string> load_catalog(const std::string& language) {
  std::map<std::string, std::string> entries;
  NSString* path = [ns(i18n::directory())
      stringByAppendingFormat:@"/%@.lproj/Localizable.strings", ns(language)];
  NSData* data = [NSData dataWithContentsOfFile:path];
  if (!data) return entries;
  NSError* error = nil;
  id table = [NSPropertyListSerialization propertyListWithData:data
                                                       options:0
                                                        format:nil
                                                         error:&error];
  if (![table isKindOfClass:NSDictionary.class]) {
    std::fprintf(stderr, "seekerd: unreadable catalog %s: %s\n",
                 path.UTF8String, error.localizedDescription.UTF8String);
    return entries;
  }
  for (NSString* key in table)
    if ([table[key] isKindOfClass:NSString.class])
      entries[key.UTF8String] = [table[key] UTF8String];
  return entries;
}

const std::map<std::string, std::string>& cached_catalog(
    const std::string& language) {
  auto& catalogs = state().catalogs;
  auto it = catalogs.find(language);
  if (it == catalogs.end())
    it = catalogs.emplace(language, load_catalog(language)).first;
  return it->second;
}

std::string substitute(const std::string& format,
                       const std::vector<std::string>& args) {
  std::string out;
  for (size_t i = 0; i < format.size(); ++i) {
    if (format[i] != '%') {
      out += format[i];
      continue;
    }
    if (i + 1 < format.size() && format[i + 1] == '%') {
      out += '%';
      ++i;
      continue;
    }
    // %N$@ : positional argument N (1-based).
    size_t j = i + 1, n = 0;
    while (j < format.size() && std::isdigit(static_cast<unsigned char>(format[j])))
      n = n * 10 + (format[j++] - '0');
    if (n > 0 && j + 1 < format.size() && format[j] == '$' &&
        format[j + 1] == '@' && n <= args.size()) {
      out += args[n - 1];
      i = j + 1;
      continue;
    }
    out += '%';
  }
  return out;
}

}  // namespace

namespace i18n {

void set_directory(const std::string& path) {
  state().directory = path;
  state().directory_resolved = true;
  state().catalogs.clear();
}

std::string directory() {
  if (!state().directory_resolved) {
    state().directory = find_directory();
    state().directory_resolved = true;
  }
  return state().directory;
}

void set_language(const std::string& language) { state().language = language; }

std::string language() {
  if (state().language.empty())
    state().language = preferred_language(available_languages());
  return state().language;
}

std::vector<std::string> available_languages() {
  std::vector<std::string> languages;
  NSArray<NSString*>* entries =
      [NSFileManager.defaultManager contentsOfDirectoryAtPath:ns(directory())
                                                        error:nil];
  for (NSString* entry in entries)
    if ([entry.pathExtension isEqualToString:@"lproj"])
      languages.push_back(entry.stringByDeletingPathExtension.UTF8String);
  std::sort(languages.begin(), languages.end());
  return languages;
}

std::map<std::string, std::string> catalog(const std::string& language) {
  return cached_catalog(language);
}

std::string text(const std::string& key, const std::vector<std::string>& args) {
  for (const std::string& language : {i18n::language(), std::string("en")}) {
    const auto& entries = cached_catalog(language);
    const auto it = entries.find(key);
    if (it != entries.end()) return substitute(it->second, args);
  }
  // No translation at all: keep the arguments readable after the key.
  std::string fallback = key;
  for (size_t i = 0; i < args.size(); ++i)
    fallback += (i == 0 ? ": " : ", ") + args[i];
  return fallback;
}

}  // namespace i18n
