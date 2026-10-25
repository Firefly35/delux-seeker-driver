#import "i18n_macos.hpp"

#import <Foundation/Foundation.h>

#include <cstdio>

#include "i18n.hpp"

void init_i18n_macos() {
  i18n::set_preferred_languages([] {
    std::vector<std::string> languages;
    for (NSString* language in NSLocale.preferredLanguages)
      languages.emplace_back(language.UTF8String);
    return languages;
  });

  NSString* executable_dir =
      NSBundle.mainBundle.executablePath.stringByDeletingLastPathComponent;
  NSArray<NSString*>* candidates = @[
    NSBundle.mainBundle.resourcePath ?: @"",
    [executable_dir stringByAppendingPathComponent:@"locales"],
    [executable_dir stringByAppendingPathComponent:@"../share/seekerd/locales"],
  ];
  for (NSString* candidate in candidates) {
    BOOL is_directory = NO;
    if (candidate.length &&
        [NSFileManager.defaultManager
            fileExistsAtPath:[candidate stringByAppendingPathComponent:@"en.lproj"]
                 isDirectory:&is_directory] &&
        is_directory) {
      i18n::set_directories({candidate.stringByStandardizingPath.UTF8String});
      return;
    }
  }
  // Without catalogs every message would show as its key: say it once.
  std::fprintf(stderr, "seekerd: localization catalogs not found, messages "
                       "are shown as keys\n");
}
