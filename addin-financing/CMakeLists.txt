cmake_minimum_required(VERSION 3.15)
project(addin-financing)

include(GenerateG1A)
include(Fxconv)
find_package(Gint 2.9 REQUIRED)

add_executable(addin-financing
  src/main.c
  src/ui.c
  src/ch1.c
  src/ch2.c
  src/ch3.c
  src/ch4.c
)
target_compile_options(addin-financing PRIVATE -Wall -Wextra -Os)
target_link_libraries(addin-financing Gint::Gint)

if("${FXSDK_PLATFORM_LONG}" STREQUAL fx9860G)
  # fx-9860G series -> .g1a (icon 30x17)
  generate_g1a(TARGET addin-financing OUTPUT "FINANCE.g1a"
    NAME "FINANCE" ICON assets-fx/icon.png)
elseif("${FXSDK_PLATFORM_LONG}" STREQUAL fxCG50)
  generate_g3a(TARGET addin-financing OUTPUT "FINANCE.g3a"
    NAME "FINANCE" ICONS assets-fx/icon.png assets-fx/icon.png)
endif()
