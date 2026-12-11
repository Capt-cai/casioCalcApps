cmake_minimum_required(VERSION 3.15)
project(FlipIn C)
if(NOT "${FXSDK_PLATFORM_LONG}" STREQUAL "fxCG50")
  message(FATAL_ERROR "FlipIn requires the fx-CG50 build target")
endif()

include(GenerateG3A)
find_package(Gint 2.9 REQUIRED)
set(FF_CORE "${CMAKE_CURRENT_SOURCE_DIR}/../ecen21/src")
add_executable(FlipIn src/main.c src/solver.c "${FF_CORE}/flipflop.c")
target_include_directories(FlipIn PRIVATE "${FF_CORE}")
target_compile_options(FlipIn PRIVATE -Wall -Wextra -Werror -Os -fstack-usage
  -ffunction-sections -fdata-sections)
target_link_options(FlipIn PRIVATE -Wl,--gc-sections)
target_link_libraries(FlipIn PRIVATE Gint::Gint)

find_package(Python3 REQUIRED COMPONENTS Interpreter)
set(ICON "${CMAKE_CURRENT_BINARY_DIR}/icon.png")
set(SELECTED "${CMAKE_CURRENT_BINARY_DIR}/selected.png")
add_custom_command(OUTPUT "${ICON}" "${SELECTED}"
  COMMAND Python3::Interpreter "${CMAKE_CURRENT_SOURCE_DIR}/icons.py" "${ICON}" "${SELECTED}"
  DEPENDS icons.py VERBATIM)
add_custom_target(FlipInIcons DEPENDS "${ICON}" "${SELECTED}")
add_dependencies(FlipIn FlipInIcons)
generate_g3a(TARGET FlipIn OUTPUT "FlipIn.g3a" NAME "FlipIn"
  VERSION "01.00.0000" ICONS "${ICON}" "${SELECTED}")
