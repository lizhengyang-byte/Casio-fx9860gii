cmake_minimum_required(VERSION 3.15)
project(addin-soil-zh)

include(GenerateG1A)
include(Fxconv)
find_package(Gint 2.9 REQUIRED)

add_executable(addin-soil-zh
  src/main.c
  src/ui.c
  src/font.c
  src/ch1.c
  src/ch2.c
  src/ch3.c
  src/ch4.c
  src/ch5.c
  src/ch6.c
)
target_compile_options(addin-soil-zh PRIVATE -Wall -Wextra -Os)
target_link_libraries(addin-soil-zh Gint::Gint)

if("${FXSDK_PLATFORM_LONG}" STREQUAL fx9860G)
  # fx-9860G series -> .g1a (icon 30x17)
  generate_g1a(TARGET addin-soil-zh OUTPUT "SOILZH.g1a"
    NAME "SOILZH" ICON assets-fx/icon.png)
elseif("${FXSDK_PLATFORM_LONG}" STREQUAL fxCG50)
  generate_g3a(TARGET addin-soil-zh OUTPUT "SOILZH.g3a"
    NAME "SOILZH" ICONS assets-fx/icon.png assets-fx/icon.png)
endif()
