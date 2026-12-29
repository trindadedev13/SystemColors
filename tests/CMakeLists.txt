# Tests for the PC: cmake -B build && cmake --build build && ctest --test-dir build
add_executable(palette_tool palette_tool.c)
target_link_libraries(palette_tool PRIVATE core)

# The root code again, with files from a temporary folder instead of /data.
set(ROOT_TEST_DIR ${CMAKE_CURRENT_BINARY_DIR}/root)
add_executable(root_tool root_tool.c
  ${PROJECT_SOURCE_DIR}/src/root/access.c
  ${PROJECT_SOURCE_DIR}/src/root/material.c
  ${PROJECT_SOURCE_DIR}/src/root/overlay.c
  ${PROJECT_SOURCE_DIR}/src/root/shell.c
  ${PROJECT_SOURCE_DIR}/src/root/task.c)
target_compile_definitions(root_tool PRIVATE
  LAST_PALETTE_PATH="${ROOT_TEST_DIR}/last.txt" BACKUP_PATH="${ROOT_TEST_DIR}/backup.txt")
target_link_libraries(root_tool PRIVATE core)
add_test(NAME root COMMAND ${CMAKE_CURRENT_SOURCE_DIR}/root_test.sh
  $<TARGET_FILE:palette_tool> $<TARGET_FILE:root_tool> ${ROOT_TEST_DIR})

add_test(NAME shizuku COMMAND ${CMAKE_CURRENT_SOURCE_DIR}/shizuku_test.sh
  $<TARGET_FILE:root_tool> ${CMAKE_CURRENT_BINARY_DIR}/shizuku)

# scheme_expected.txt was made by Google's Java code (material-color-utilities)
add_executable(scheme_tool scheme_tool.c)
target_link_libraries(scheme_tool PRIVATE core)
add_test(NAME scheme COMMAND sh -c "$<TARGET_FILE:scheme_tool> FF4081 12AB9F D0C020 0000FF | cmp - ${CMAKE_CURRENT_SOURCE_DIR}/scheme_expected.txt")

add_executable(theme_test theme_test.c)
target_link_libraries(theme_test PRIVATE core)
add_test(NAME theme COMMAND theme_test)

# Draws the real interface on a headless Vulkan surface. Needs a driver with
# VK_EXT_headless_surface (lavapipe), the validation layers and a .ttf:
#   cmake -B build -DTEST_FONT=/path/Roboto-Regular.ttf
set(TEST_FONT "" CACHE FILEPATH "Font for the UI test")
add_executable(ui_test ui_test.c test_strings.c capture.c)
target_link_libraries(ui_test PRIVATE core)
target_include_directories(ui_test PRIVATE .)
target_compile_definitions(core PRIVATE RENDERER_CAPTURE)
if(TEST_FONT)
  add_test(NAME ui COMMAND ui_test ${TEST_FONT} ${PROJECT_SOURCE_DIR}/res/values-pt/strings.xml
    ${CMAKE_CURRENT_BINARY_DIR})
  set_tests_properties(ui PROPERTIES FAIL_REGULAR_EXPRESSION "FAIL;VUID;[Vv]alidation")
endif()
