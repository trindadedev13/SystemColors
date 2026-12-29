cmake_minimum_required(VERSION 3.22)
project(vkui VERSION 0.1.0 LANGUAGES C)

# With add_subdirectory(), link the target vkui::vkui and that is all.
add_library(vkui STATIC
  src/color.c
  src/color_picker.c
  src/context.c
  src/draw.c
  src/gpu_atlas.c
  src/gpu_capture.c
  src/gpu_commands.c
  src/gpu_device.c
  src/gpu_frame.c
  src/gpu_memory.c
  src/gpu_pipeline.c
  src/gpu_swapchain.c
  src/input.c
  src/keyboard.c
  src/layout.c
  src/text.c
  src/widgets.c)
add_library(vkui::vkui ALIAS vkui)

target_include_directories(vkui PUBLIC include)
target_include_directories(vkui PRIVATE src)
target_include_directories(vkui SYSTEM PRIVATE third_party)
target_compile_options(vkui PRIVATE -Wall -Wextra -Wshadow)
target_link_libraries(vkui PUBLIC m ${CMAKE_DL_LIBS})
set_target_properties(vkui PROPERTIES
  C_STANDARD 11
  C_EXTENSIONS ON
  C_VISIBILITY_PRESET hidden
  POSITION_INDEPENDENT_CODE ON)

if(ANDROID)
  target_sources(vkui PRIVATE
    src/android/activity.c
    src/android/events.c
    src/android/font.c
    src/android/loop.c)
  target_link_libraries(vkui PUBLIC android log)
endif()

if(CMAKE_SOURCE_DIR STREQUAL PROJECT_SOURCE_DIR AND NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()

option(VKUI_EXAMPLES "Build the example (Android)" OFF)
option(VKUI_TESTS "Build the tests (PC)" OFF)
if(VKUI_EXAMPLES AND ANDROID)
  add_subdirectory(examples/gallery)
endif()
if(VKUI_TESTS AND NOT ANDROID)
  enable_testing()
  add_subdirectory(tests)
endif()
