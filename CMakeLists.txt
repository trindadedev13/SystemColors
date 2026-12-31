cmake_minimum_required(VERSION 3.22)
project(system_colors LANGUAGES C)
enable_testing()

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_VISIBILITY_PRESET hidden)
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()

include(cmake/GenerateR.cmake)
generate_r(${PROJECT_SOURCE_DIR}/res/values/strings.xml ${CMAKE_BINARY_DIR}/generated)

# The UI library, a git submodule.
if(NOT EXISTS ${PROJECT_SOURCE_DIR}/libs/vulkui/CMakeLists.txt)
  message(FATAL_ERROR "VulkUI is missing, run: git submodule update --init")
endif()
if(NOT ANDROID)
  set(TEST_FONT "" CACHE FILEPATH "Font for the UI tests, see tests/CMakeLists.txt")
  set(VULKUI_TESTS ON) # for vulkui_headless, which ui_test uses
  set(VULKUI_APP OFF) # only Android has this app
endif()
add_subdirectory(libs/vulkui)

# Everything that does not depend on Android, so the tests can run on a PC.
add_library(core STATIC
  ${CMAKE_BINARY_DIR}/generated/R.c
  src/settings.c
  src/strings.c
  src/material/hct.c
  src/material/scheme.c
  src/material/style.c
  src/material/temperature.c
  src/palette/color.c
  src/palette/palette.c
  src/root/access.c
  src/root/android_palette.c
  src/root/json.c
  src/root/material.c
  src/root/message.c
  src/root/overlay.c
  src/root/shell.c
  src/root/task.c
  src/theme/editor.c
  src/theme/theme.c
  src/theme/theme_store.c
  src/ui/access_dialog.c
  src/ui/action_bar.c
  src/ui/color_sheet.c
  src/ui/editor_page.c
  src/ui/panel_card.c
  src/ui/save_dialog.c
  src/ui/settings_page.c
  src/ui/sheet.c
  src/ui/styles_page.c
  src/ui/themes_page.c
  src/ui/ui.c)
target_include_directories(core PUBLIC src ${CMAKE_BINARY_DIR}/generated)
target_compile_definitions(core PUBLIC _GNU_SOURCE)
target_compile_options(core PUBLIC -Wall -Wextra)
set_target_properties(core PROPERTIES POSITION_INDEPENDENT_CODE ON)
target_link_libraries(core PUBLIC vulkui::adaptive m)

if(ANDROID)
  add_library(system_colors SHARED
    src/android/app.c
    src/android/resources.c
    src/android/shizuku.c)
  target_link_libraries(system_colors PRIVATE core vulkui::app)
  # 16384: newer phones use 16 KB pages
  target_link_options(system_colors PRIVATE
    -Wl,-z,max-page-size=16384 -Wl,--no-undefined -Wl,--gc-sections -s)
  set_target_properties(system_colors PROPERTIES
    LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR})
else()
  add_subdirectory(tests)
endif()
