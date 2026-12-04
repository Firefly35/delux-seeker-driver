cmake_minimum_required(VERSION 3.20)
project(seekerd VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

enable_testing()
add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/../common ${CMAKE_BINARY_DIR}/common)

# Portable part: key resolution and event translation. It builds anywhere,
# so that its tests also run on a non-Linux development machine.
add_library(seekerd_linux_core STATIC src/keymap_linux.cpp src/remapper.cpp)
target_include_directories(seekerd_linux_core PUBLIC src)
target_link_libraries(seekerd_linux_core PUBLIC seekerd_common)

# Panel actions: portable as well, tested everywhere.
add_library(seeker_panel_core STATIC panel/LinuxPresets.cpp)
target_include_directories(seeker_panel_core PUBLIC panel)
target_compile_features(seeker_panel_core PUBLIC cxx_std_20)
target_compile_options(seeker_panel_core PRIVATE ${SEEKERD_STRICT_WARNINGS})

# Catalogs: the shared Common.strings and Linux's Localizable.strings (seekerd)
# and Panel.strings (panel), merged into the same <language>.lproj folders.
set(LOCALE_FILES ${SEEKERD_COMMON_LOCALE_FILES}
                 ${CMAKE_SOURCE_DIR}/resources/en.lproj/Localizable.strings
                 ${CMAKE_SOURCE_DIR}/resources/fr.lproj/Localizable.strings
                 ${CMAKE_SOURCE_DIR}/resources/en.lproj/Panel.strings
                 ${CMAKE_SOURCE_DIR}/resources/fr.lproj/Panel.strings)
add_custom_target(seekerd_locales ALL
  COMMAND ${CMAKE_COMMAND} -E copy_directory ${SEEKERD_COMMON_DIR}/resources
          ${CMAKE_BINARY_DIR}/locales
  COMMAND ${CMAKE_COMMAND} -E copy_directory ${CMAKE_SOURCE_DIR}/resources
          ${CMAKE_BINARY_DIR}/locales
  DEPENDS ${LOCALE_FILES})

if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
  # Host setup shared by seekerd and the panel: config path, catalogs.
  add_library(seekerd_host STATIC src/host_linux.cpp)
  target_link_libraries(seekerd_host PUBLIC seekerd_common)

  add_executable(seekerd src/main.cpp src/evdev.cpp)
  target_link_libraries(seekerd PRIVATE seekerd_linux_core seekerd_host)
  add_dependencies(seekerd seekerd_locales)

  # End-to-end test of the real binary on fake uinput mice. Not in ctest:
  # it needs root and /dev/uinput (tests/run_e2e.sh runs it in a container).
  add_executable(e2e_uinput tests/e2e_uinput.cpp)

  include(GNUInstallDirs)
  install(TARGETS seekerd DESTINATION ${CMAKE_INSTALL_BINDIR})
  install(DIRECTORY ${SEEKERD_COMMON_DIR}/resources/ resources/
          DESTINATION ${CMAKE_INSTALL_DATADIR}/seekerd/locales)
  # systemd searches /usr/local/lib too; udev only reads /etc and /usr/lib.
  install(FILES packaging/seekerd.service
          DESTINATION ${CMAKE_INSTALL_LIBDIR}/systemd/user)
  install(FILES packaging/uinput.conf
          DESTINATION ${CMAKE_INSTALL_LIBDIR}/modules-load.d)
  set(UDEV_RULES_DIR /etc/udev/rules.d CACHE PATH "udev rules directory")
  install(FILES packaging/70-seekerd.rules DESTINATION ${UDEV_RULES_DIR})

  # Settings panel (Qt 6 Widgets, LGPL: linked dynamically). Built when Qt
  # is found; SEEKERD_REQUIRE_PANEL makes a missing Qt an error (CI).
  option(SEEKERD_REQUIRE_PANEL "Fail if Qt 6 (Widgets, Test) is missing" OFF)
  if(SEEKERD_REQUIRE_PANEL)
    find_package(Qt6 REQUIRED COMPONENTS Widgets Test)
  else()
    find_package(Qt6 COMPONENTS Widgets)
  endif()
  if(Qt6_FOUND)
    add_library(seeker_panel_ui STATIC panel/PanelWindow.cpp panel/MouseWidget.cpp
                panel/QtCanvas.cpp)
    target_link_libraries(seeker_panel_ui PUBLIC seeker_panel_core seekerd_linux_core
                          seekerd_host seekerd_artwork Qt6::Widgets)
    target_compile_options(seeker_panel_ui PRIVATE ${SEEKERD_STRICT_WARNINGS})
    add_executable(seeker-panel panel/main.cpp)
    target_link_libraries(seeker-panel PRIVATE seeker_panel_ui)
    target_compile_options(seeker-panel PRIVATE ${SEEKERD_STRICT_WARNINGS})
    add_dependencies(seeker-panel seekerd_locales)
    install(TARGETS seeker-panel DESTINATION ${CMAKE_INSTALL_BINDIR})
    install(FILES packaging/seeker-panel.desktop
            DESTINATION ${CMAKE_INSTALL_DATADIR}/applications)
    # Icon of the desktop entry: the silhouette in the fixed sizes up to
    # 32 px (menus, panels), the detailed icon for every other size.
    install(FILES ${SEEKERD_COMMON_DIR}/icon/seeker-panel.svg
            DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/scalable/apps)
    foreach(size 16x16 22x22 24x24 32x32)
      install(FILES ${SEEKERD_COMMON_DIR}/icon/seeker-panel-small.svg
              DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/${size}/apps
              RENAME seeker-panel.svg)
    endforeach()

    # The window driven without a screen: clicks write the config.
    find_package(Qt6 COMPONENTS Test)
    if(Qt6Test_FOUND)
      add_executable(TestPanelWindow tests/TestPanelWindow.cpp)
      target_link_libraries(TestPanelWindow PRIVATE seeker_panel_ui Qt6::Test)
      target_compile_options(TestPanelWindow PRIVATE ${SEEKERD_STRICT_WARNINGS})
      add_dependencies(TestPanelWindow seekerd_locales)
      add_test(NAME panel_window COMMAND TestPanelWindow)
      set_tests_properties(panel_window PROPERTIES
        ENVIRONMENT "QT_QPA_PLATFORM=offscreen;SEEKERD_LANG=en")
    endif()
  else()
    message(STATUS "Qt 6 Widgets not found: the panel is not built")
  endif()
else()
  message(STATUS "Not on Linux: building the portable part and its tests only")
endif()

foreach(test remapper keymap_linux)
  add_executable(test_${test} tests/test_${test}.cpp)
  target_link_libraries(test_${test} PRIVATE seekerd_linux_core)
  add_test(NAME ${test} COMMAND test_${test})
endforeach()

add_executable(TestLinuxPresets tests/TestLinuxPresets.cpp)
target_link_libraries(TestLinuxPresets PRIVATE seeker_panel_core seekerd_linux_core)
target_compile_options(TestLinuxPresets PRIVATE ${SEEKERD_STRICT_WARNINGS})
add_test(NAME linux_presets COMMAND TestLinuxPresets)

add_test(NAME catalogs COMMAND test_catalogs
  --catalogs ${SEEKERD_COMMON_DIR}/resources ${CMAKE_SOURCE_DIR}/resources
  --sources ${SEEKERD_COMMON_DIR}/src ${CMAKE_SOURCE_DIR}/src
            ${CMAKE_SOURCE_DIR}/panel
  --min-keys 90)
