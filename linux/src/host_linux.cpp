#include "host_linux.hpp"

#include <cstdio>
#include <cstdlib>
#include <filesystem>

#include "i18n.hpp"

namespace fs = std::filesystem;

std::string default_config_path() {
  const char* home = std::getenv("HOME");
  return std::string(home ? home : "") + "/.config/seekerd.conf";
}

void init_i18n_linux() {
  std::error_code ec;
  const fs::path exe = fs::read_symlink("/proc/self/exe", ec);
  const fs::path dir = exe.parent_path();
  for (const fs::path& candidate :
       {dir / "locales", dir / ".." / "share" / "seekerd" / "locales"}) {
    if (fs::is_directory(candidate / "en.lproj", ec)) {
      i18n::set_directories({fs::weakly_canonical(candidate, ec).string()});
      return;
    }
  }
  std::fprintf(stderr, "seekerd: localization catalogs not found, messages "
                       "are shown as keys\n");
}
