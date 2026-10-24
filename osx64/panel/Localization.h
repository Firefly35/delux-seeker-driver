#pragma once

#import <Foundation/Foundation.h>

#include <string>
#include <vector>

#include "../src/i18n.hpp"

// Catalog lookup for the AppKit side (see src/i18n.hpp).
inline NSString* L(NSString* key, NSArray<NSString*>* args = @[]) {
  std::vector<std::string> values;
  for (NSString* arg in args) values.emplace_back(arg.UTF8String);
  return [NSString stringWithUTF8String:i18n::text(key.UTF8String, values).c_str()];
}
