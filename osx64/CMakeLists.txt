cmake_minimum_required(VERSION 3.20)
project(seekerd VERSION 1.0.0 LANGUAGES CXX OBJCXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_OBJCXX_STANDARD 20)

if(NOT APPLE)
  message(FATAL_ERROR "seekerd is a macOS-only tool")
endif()

find_library(CARBON Carbon REQUIRED)
find_library(APPKIT AppKit REQUIRED)
find_library(IOKIT IOKit REQUIRED)
find_library(APPLICATIONSERVICES ApplicationServices REQUIRED)
find_library(COREGRAPHICS CoreGraphics REQUIRED)
find_library(COREFOUNDATION CoreFoundation REQUIRED)
find_library(FOUNDATION Foundation REQUIRED)

enable_testing()
add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/../common ${CMAKE_BINARY_DIR}/common)

# macOS core: key resolution in the active keyboard layout, panel presets.
add_library(seekerd_core STATIC src/keymap.cpp src/presets.cpp)
target_include_directories(seekerd_core PUBLIC src)
target_link_libraries(seekerd_core PUBLIC seekerd_common ${CARBON}
                      ${COREGRAPHICS} ${COREFOUNDATION})

# macOS side of localization: preferred languages and catalog location.
add_library(seekerd_i18n STATIC src/i18n_macos.mm)
target_compile_options(seekerd_i18n PRIVATE -fobjc-arc)
target_include_directories(seekerd_i18n PUBLIC src)
target_link_libraries(seekerd_i18n PUBLIC seekerd_common ${FOUNDATION})

# Catalogs: the shared Common.strings and macOS's Localizable.strings, merged
# into the same <language>.lproj folders.
set(LOCALE_FILES ${SEEKERD_COMMON_LOCALE_FILES}
                 ${CMAKE_SOURCE_DIR}/resources/en.lproj/Localizable.strings
                 ${CMAKE_SOURCE_DIR}/resources/fr.lproj/Localizable.strings)
add_custom_target(seekerd_locales ALL
  COMMAND ${CMAKE_COMMAND} -E copy_directory ${SEEKERD_COMMON_DIR}/resources
          ${CMAKE_BINARY_DIR}/locales
  COMMAND ${CMAKE_COMMAND} -E copy_directory ${CMAKE_SOURCE_DIR}/resources
          ${CMAKE_BINARY_DIR}/locales
  DEPENDS ${LOCALE_FILES})

add_executable(seekerd src/main.cpp src/event_tap.cpp src/device_watch.cpp
               src/actions.mm)
target_link_libraries(seekerd PRIVATE seekerd_core seekerd_i18n ${APPKIT}
                      ${IOKIT} ${APPLICATIONSERVICES})
add_dependencies(seekerd seekerd_locales)
install(TARGETS seekerd DESTINATION bin)
install(DIRECTORY ${SEEKERD_COMMON_DIR}/resources/ resources/
        DESTINATION share/seekerd/locales)

# Settings panel (AppKit app): writes the config, notifies seekerd.
add_executable(seeker_panel MACOSX_BUNDLE panel/main.mm panel/MouseView.mm
               panel/PanelController.mm panel/Artwork.mm
               panel/ArtworkStylized.mm
               panel/ArtworkViews.mm panel/AppKitCanvas.mm ${LOCALE_FILES}
               panel/SeekerPanel.icns)
# App icon, built from common/icon by common/icon/make_icon.py --icns.
set_source_files_properties(panel/SeekerPanel.icns PROPERTIES
  MACOSX_PACKAGE_LOCATION Resources)
set_source_files_properties(panel/AppKitCanvas.mm PROPERTIES
  COMPILE_OPTIONS "${SEEKERD_STRICT_WARNINGS}")
foreach(file ${LOCALE_FILES})
  get_filename_component(lproj ${file} DIRECTORY)
  get_filename_component(lproj ${lproj} NAME)
  set_source_files_properties(${file} PROPERTIES
    MACOSX_PACKAGE_LOCATION Resources/${lproj})
endforeach()
set_target_properties(seeker_panel PROPERTIES
  OUTPUT_NAME "SeekerPanel"
  MACOSX_BUNDLE_BUNDLE_NAME "Seeker Panel"
  MACOSX_BUNDLE_GUI_IDENTIFIER "io.github.firefly35.seekerpanel"
  MACOSX_BUNDLE_ICON_FILE "SeekerPanel.icns"
  MACOSX_BUNDLE_SHORT_VERSION_STRING "${PROJECT_VERSION}")
target_compile_options(seeker_panel PRIVATE -fobjc-arc)
target_link_libraries(seeker_panel PRIVATE seekerd_core seekerd_i18n seekerd_artwork
                      ${APPKIT})

# Installer: cmake --build build --target pkg → build/SeekerDriver-<version>.pkg
add_custom_target(pkg
  COMMAND ${CMAKE_SOURCE_DIR}/packaging/build_pkg.sh ${CMAKE_BINARY_DIR}
          ${PROJECT_VERSION}
  DEPENDS seekerd seeker_panel seekerd_locales
  VERBATIM)

add_executable(test_keymap tests/test_keymap.cpp)
target_link_libraries(test_keymap PRIVATE seekerd_core)
add_test(NAME keymap COMMAND test_keymap)

add_executable(test_macos_codes tests/test_macos_codes.cpp)
target_link_libraries(test_macos_codes PRIVATE seekerd_core)
add_test(NAME macos_codes COMMAND test_macos_codes)

add_executable(test_presets tests/test_presets.cpp)
target_link_libraries(test_presets PRIVATE seekerd_core)
add_test(NAME presets COMMAND test_presets)

add_executable(test_i18n tests/test_i18n.mm)
target_compile_options(test_i18n PRIVATE -fobjc-arc)
target_compile_definitions(test_i18n PRIVATE
  SOURCE_DIR="${CMAKE_SOURCE_DIR}" COMMON_DIR="${SEEKERD_COMMON_DIR}")
target_link_libraries(test_i18n PRIVATE seekerd_i18n)
add_dependencies(test_i18n seekerd_locales)
add_test(NAME i18n COMMAND test_i18n)

add_test(NAME catalogs COMMAND test_catalogs
  --catalogs ${SEEKERD_COMMON_DIR}/resources ${CMAKE_SOURCE_DIR}/resources
  --sources ${SEEKERD_COMMON_DIR}/src ${CMAKE_SOURCE_DIR}/src
            ${CMAKE_SOURCE_DIR}/panel
  --min-keys 100)
