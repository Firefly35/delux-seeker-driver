#pragma once

#include <string>

// Host setup shared by seekerd and the panel on Linux.

// ~/.config/seekerd.conf
std::string default_config_path();

// Catalogs next to the executable (build tree), then installed ones.
void init_i18n_linux();
