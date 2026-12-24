cmake_minimum_required(VERSION 3.15)
project(addin-soil)

include(GenerateG1A)
include(Fxconv)
find_package(Gint 2.9 REQUIRED)

add_executable(addin-soil
  src/main.c
  src/ui.c
  src/ch1.c
  src/ch2.c
  src/ch3.c
  src/ch4.c
  src/ch5.c
)
target_compile_options(addin-soil PRIVATE -Wall -Wextra -Os)
target_link_libraries(addin-soil Gint::Gint)

if("${FXSDK_PLATFORM_LONG}" STREQUAL fx9860G)
  # fx-9860G 系列 -> .g1a（图标 30x17）
  generate_g1a(TARGET addin-soil OUTPUT "SOIL.g1a"
    NAME "SOIL" ICON assets-fx/icon.png)
elseif("${FXSDK_PLATFORM_LONG}" STREQUAL fxCG50)
  generate_g3a(TARGET addin-soil OUTPUT "SOIL.g3a"
    NAME "SOIL" ICONS assets-fx/icon.png assets-fx/icon.png)
endif()
