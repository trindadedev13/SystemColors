cmake_minimum_required(VERSION 3.22)
project(oneui_colors LANGUAGES C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_VISIBILITY_PRESET hidden)
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()

include(cmake/GenerateR.cmake)
generate_r(${PROJECT_SOURCE_DIR}/res/values/strings.xml ${CMAKE_BINARY_DIR}/generated)

# Everything that does not depend on Android, so the tests can run on a PC.
add_library(core STATIC
  ${CMAKE_BINARY_DIR}/generated/R.c
  src/strings.c
  src/material/hct.c
  src/material/scheme.c
  src/material/style.c
  src/material/temperature.c
  src/palette/color.c
  src/palette/palette.c
  src/root/access.c
  src/root/json.c
  src/root/material.c
  src/root/message.c
  src/root/overlay.c
  src/root/shell.c
  src/root/task.c
  src/theme/editor.c
  src/theme/theme.c
  src/theme/theme_store.c
  src/ui/action_bar.c
  src/ui/color_picker.c
  src/ui/color_sheet.c
  src/ui/draw.c
  src/ui/editor_page.c
  src/ui/hex_sheet.c
  src/ui/input.c
  src/ui/keyboard.c
  src/ui/save_sheet.c
  src/ui/sheet.c
  src/ui/style.c
  src/ui/styles_page.c
  src/ui/text.c
  src/ui/themes_page.c
  src/ui/ui.c
  src/ui/widgets.c
  src/vk/renderer.c
  src/vk/vk_atlas.c
  src/vk/vk_commands.c
  src/vk/vk_device.c
  src/vk/vk_memory.c
  src/vk/vk_pipeline.c
  src/vk/vk_swapchain.c)
target_include_directories(core PUBLIC src ${CMAKE_BINARY_DIR}/generated)
target_include_directories(core SYSTEM PRIVATE third_party)
target_compile_definitions(core PUBLIC _GNU_SOURCE)
target_compile_options(core PUBLIC -Wall -Wextra)
set_target_properties(core PROPERTIES POSITION_INDEPENDENT_CODE ON)
target_link_libraries(core PUBLIC m ${CMAKE_DL_LIBS})

if(ANDROID)
  add_library(oneui_colors SHARED
    src/android/app.c
    src/android/events.c
    src/android/main.c
    src/android/resources.c
    src/android/shizuku.c
    src/android/system_font.c)
  target_link_libraries(oneui_colors PRIVATE core android log)
  # 16384: newer phones use 16 KB pages
  target_link_options(oneui_colors PRIVATE
    -Wl,-z,max-page-size=16384 -Wl,--no-undefined -Wl,--gc-sections -s)
  set_target_properties(oneui_colors PROPERTIES
    LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR})
else()
  enable_testing()
  add_subdirectory(tests)
endif()
