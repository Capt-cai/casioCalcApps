cmake_minimum_required(VERSION 3.15)
project(NetCalc C)
include(GenerateG3A)
find_package(Gint 2.9 REQUIRED)
add_executable(NetCalc main.c net.c)
target_compile_options(NetCalc PRIVATE -Wall -Wextra -Werror -Os -fstack-usage)
target_link_libraries(NetCalc PRIVATE Gint::Gint)
generate_g3a(TARGET NetCalc OUTPUT "NetCalc.g3a" NAME "NetCalc"
  VERSION "01.00.0000" ICONS icon.png selected.png)
