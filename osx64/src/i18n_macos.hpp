#pragma once

// Plugs macOS into i18n (see i18n.hpp): preferred languages from the system,
// catalogs from the app bundle or next to the executable (locales/, then
// ../share/seekerd/locales for an installed seekerd).
void init_i18n_macos();
