# Alone, or with -DVKUI_EXAMPLES=ON in the library.
cmake_minimum_required(VERSION 3.22)
project(vkui_gallery LANGUAGES C)

if(NOT TARGET vkui)
  add_subdirectory(../.. vkui)
endif()

add_library(gallery SHARED gallery.c main.c)
target_link_libraries(gallery PRIVATE vkui::vkui)
target_link_options(gallery PRIVATE -Wl,-z,max-page-size=16384 -Wl,--no-undefined)
set_target_properties(gallery PROPERTIES
  LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR})
