# Needs a Vulkan driver with VK_EXT_headless_surface (lavapipe), the validation
# layers and a .ttf:
#   cmake -B build -DVKUI_TESTS=ON -DVKUI_TEST_FONT=/path/Roboto-Regular.ttf
set(VKUI_TEST_FONT "" CACHE FILEPATH "Font for the tests")
add_library(vkui_headless STATIC headless.c)
target_link_libraries(vkui_headless PUBLIC vkui::vkui)
target_include_directories(vkui_headless PUBLIC .)

add_executable(vkui_test vkui_test.c ../examples/gallery/gallery.c)
target_include_directories(vkui_test PRIVATE ../examples/gallery)
target_compile_options(vkui_test PRIVATE -Wall -Wextra)
target_link_libraries(vkui_test PRIVATE vkui_headless)
if(VKUI_TEST_FONT)
  add_test(NAME vkui COMMAND vkui_test ${VKUI_TEST_FONT} ${CMAKE_CURRENT_BINARY_DIR})
  set_tests_properties(vkui PROPERTIES FAIL_REGULAR_EXPRESSION "FAIL;VUID;[Vv]alidation")
endif()
