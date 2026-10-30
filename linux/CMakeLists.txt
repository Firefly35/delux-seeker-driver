cmake_minimum_required(VERSION 3.20)
project(seekerd VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

enable_testing()
add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/../common ${CMAKE_BINARY_DIR}/common)

# Portable part: key resolution and event translation. It builds anywhere,
# so that its tests also run on a non-Linux development machine.
add_library(seekerd_linux_core STATIC src/keymap_linux.cpp src/remapper.cpp)
target_include_directories(seekerd_linux_core PUBLIC src)
target_link_libraries(seekerd_linux_core PUBLIC seekerd_common)

# Catalogs: the shared Common.strings and Linux's Localizable.strings,
# merged into the same <language>.lproj folders.
set(LOCALE_FILES ${SEEKERD_COMMON_LOCALE_FILES}
                 ${CMAKE_SOURCE_DIR}/resources/en.lproj/Localizable.strings
                 ${CMAKE_SOURCE_DIR}/resources/fr.lproj/Localizable.strings)
add_custom_target(seekerd_locales ALL
  COMMAND ${CMAKE_COMMAND} -E copy_directory ${SEEKERD_COMMON_DIR}/resources
          ${CMAKE_BINARY_DIR}/locales
  COMMAND ${CMAKE_COMMAND} -E copy_directory ${CMAKE_SOURCE_DIR}/resources
          ${CMAKE_BINARY_DIR}/locales
  DEPENDS ${LOCALE_FILES})

if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
  add_executable(seekerd src/main.cpp src/evdev.cpp)
  target_link_libraries(seekerd PRIVATE seekerd_linux_core)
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
else()
  message(STATUS "Not on Linux: building the portable part and its tests only")
endif()

foreach(test remapper keymap_linux)
  add_executable(test_${test} tests/test_${test}.cpp)
  target_link_libraries(test_${test} PRIVATE seekerd_linux_core)
  add_test(NAME ${test} COMMAND test_${test})
endforeach()

add_test(NAME catalogs COMMAND test_catalogs
  --catalogs ${SEEKERD_COMMON_DIR}/resources ${CMAKE_SOURCE_DIR}/resources
  --sources ${SEEKERD_COMMON_DIR}/src ${CMAKE_SOURCE_DIR}/src
  --min-keys 50)
