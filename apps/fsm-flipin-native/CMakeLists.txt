cmake_minimum_required(VERSION 3.15)
project(FlipFSM C)
if(NOT "${FXSDK_PLATFORM_LONG}" STREQUAL "fxCG50")
  message(FATAL_ERROR "FlipFSM requires the fx-CG50 build target")
endif()

include(GenerateG3A)
find_package(Gint 2.9 REQUIRED)
set(FF_CORE "${CMAKE_CURRENT_SOURCE_DIR}/../ecen21/src")
set(FLIPIN "${CMAKE_CURRENT_SOURCE_DIR}/../flip-input")
# Embed the original tool with its own entry point and preserve the standalone app.
set_source_files_properties("${FLIPIN}/src/main.c" PROPERTIES COMPILE_DEFINITIONS "main=flipin_run")
add_executable(FlipFSM src/main.c src/fsm.c "${FLIPIN}/src/main.c"
  "${FLIPIN}/src/solver.c" "${FF_CORE}/flipflop.c")
target_include_directories(FlipFSM PRIVATE "${FF_CORE}")
target_compile_options(FlipFSM PRIVATE -Wall -Wextra -Werror -Os -fstack-usage
  -ffunction-sections -fdata-sections)
target_link_options(FlipFSM PRIVATE -Wl,--gc-sections)
target_link_libraries(FlipFSM PRIVATE Gint::Gint)

find_package(Python3 REQUIRED COMPONENTS Interpreter)
set(ICON "${CMAKE_CURRENT_BINARY_DIR}/icon.png")
set(SELECTED "${CMAKE_CURRENT_BINARY_DIR}/selected.png")
add_custom_command(OUTPUT "${ICON}" "${SELECTED}"
  COMMAND Python3::Interpreter "${FLIPIN}/icons.py" "${ICON}" "${SELECTED}"
  DEPENDS "${FLIPIN}/icons.py" VERBATIM)
add_custom_target(FlipFSMIcons DEPENDS "${ICON}" "${SELECTED}")
add_dependencies(FlipFSM FlipFSMIcons)
generate_g3a(TARGET FlipFSM OUTPUT "FlipFSM.g3a" NAME "FlipFSM"
  VERSION "01.01.0000" ICONS "${ICON}" "${SELECTED}")
