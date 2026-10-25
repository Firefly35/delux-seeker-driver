# Portable core shared by the platforms: config parsing and editing,
# structured messages and localization. Included by osx64/ and linux/ with
#   add_subdirectory(<repo>/common ${CMAKE_BINARY_DIR}/common)
# after enable_testing().

add_library(seekerd_common STATIC
  src/config.cpp src/config_edit.cpp src/config_store.cpp src/i18n.cpp
  src/localized.cpp)
target_include_directories(seekerd_common PUBLIC src)
target_compile_features(seekerd_common PUBLIC cxx_std_20)

# Shared catalogs, merged by each platform with its own.
set(SEEKERD_COMMON_DIR ${CMAKE_CURRENT_SOURCE_DIR} PARENT_SCOPE)
set(SEEKERD_COMMON_LOCALE_FILES
    ${CMAKE_CURRENT_SOURCE_DIR}/resources/en.lproj/Common.strings
    ${CMAKE_CURRENT_SOURCE_DIR}/resources/fr.lproj/Common.strings
    PARENT_SCOPE)

foreach(test config config_edit config_store i18n_core)
  add_executable(test_${test} tests/test_${test}.cpp)
  target_link_libraries(test_${test} PRIVATE seekerd_common)
  add_test(NAME ${test} COMMAND test_${test})
endforeach()

# Run by each platform with its catalogs and sources (see the test's header).
add_executable(test_catalogs tests/test_catalogs.cpp)
target_link_libraries(test_catalogs PRIVATE seekerd_common)
