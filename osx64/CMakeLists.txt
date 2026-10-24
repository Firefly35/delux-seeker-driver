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

# Testable core: config parsing and key resolution.
add_library(seekerd_core STATIC src/config.cpp src/keymap.cpp
            src/config_edit.cpp src/presets.cpp src/config_store.cpp)
target_link_libraries(seekerd_core PUBLIC ${CARBON} ${COREGRAPHICS}
                      ${COREFOUNDATION})

# Localization (Foundation), shared by seekerd and the panel: the core only
# produces message keys, this layer renders them.
add_library(seekerd_i18n STATIC src/i18n.mm src/localized.cpp)
target_compile_options(seekerd_i18n PRIVATE -fobjc-arc)
target_link_libraries(seekerd_i18n PUBLIC ${FOUNDATION})

# Catalogs: <language>.lproj/Localizable.strings.
set(LOCALE_FILES resources/en.lproj/Localizable.strings
                 resources/fr.lproj/Localizable.strings)
add_custom_target(seekerd_locales ALL
  COMMAND ${CMAKE_COMMAND} -E copy_directory ${CMAKE_SOURCE_DIR}/resources
          ${CMAKE_BINARY_DIR}/locales
  DEPENDS ${LOCALE_FILES})

add_executable(seekerd src/main.cpp src/event_tap.cpp src/device_watch.cpp
               src/actions.mm)
target_link_libraries(seekerd PRIVATE seekerd_core seekerd_i18n ${APPKIT}
                      ${IOKIT} ${APPLICATIONSERVICES})
add_dependencies(seekerd seekerd_locales)
install(TARGETS seekerd DESTINATION bin)
install(DIRECTORY resources/ DESTINATION share/seekerd/locales)

# Settings panel (AppKit app): writes the config, notifies seekerd.
add_executable(seeker_panel MACOSX_BUNDLE panel/main.mm panel/MouseView.mm
               panel/PanelController.mm panel/Artwork.mm
               panel/ArtworkStylized.mm panel/ArtworkPhoto.mm
               panel/ArtworkViews.mm ${LOCALE_FILES})
foreach(file ${LOCALE_FILES})
  get_filename_component(lproj ${file} DIRECTORY)
  get_filename_component(lproj ${lproj} NAME)
  set_source_files_properties(${file} PROPERTIES
    MACOSX_PACKAGE_LOCATION Resources/${lproj})
endforeach()
set_target_properties(seeker_panel PROPERTIES
  OUTPUT_NAME "SeekerPanel"
  MACOSX_BUNDLE_BUNDLE_NAME "Seeker Panel"
  MACOSX_BUNDLE_GUI_IDENTIFIER "com.loic.seekerpanel"
  MACOSX_BUNDLE_SHORT_VERSION_STRING "${PROJECT_VERSION}")
target_compile_options(seeker_panel PRIVATE -fobjc-arc)
target_link_libraries(seeker_panel PRIVATE seekerd_core seekerd_i18n ${APPKIT})

# Installer: cmake --build build --target pkg → build/SeekerDriver-<version>.pkg
add_custom_target(pkg
  COMMAND ${CMAKE_SOURCE_DIR}/packaging/build_pkg.sh ${CMAKE_BINARY_DIR}
          ${PROJECT_VERSION}
  DEPENDS seekerd seeker_panel seekerd_locales
  VERBATIM)

enable_testing()
add_executable(test_config tests/test_config.cpp)
target_link_libraries(test_config PRIVATE seekerd_core)
add_test(NAME config COMMAND test_config)

add_executable(test_keymap tests/test_keymap.cpp)
target_link_libraries(test_keymap PRIVATE seekerd_core)
add_test(NAME keymap COMMAND test_keymap)

add_executable(test_config_edit tests/test_config_edit.cpp)
target_link_libraries(test_config_edit PRIVATE seekerd_core)
add_test(NAME config_edit COMMAND test_config_edit)

add_executable(test_presets tests/test_presets.cpp)
target_link_libraries(test_presets PRIVATE seekerd_core)
add_test(NAME presets COMMAND test_presets)

add_executable(test_config_store tests/test_config_store.cpp)
target_link_libraries(test_config_store PRIVATE seekerd_core)
add_test(NAME config_store COMMAND test_config_store)

add_executable(test_i18n tests/test_i18n.mm)
target_compile_options(test_i18n PRIVATE -fobjc-arc)
target_compile_definitions(test_i18n PRIVATE
  SOURCE_DIR="${CMAKE_SOURCE_DIR}")
target_link_libraries(test_i18n PRIVATE seekerd_core seekerd_i18n)
add_test(NAME i18n COMMAND test_i18n)
