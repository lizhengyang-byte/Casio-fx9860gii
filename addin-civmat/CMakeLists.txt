cmake_minimum_required(VERSION 3.15)
project(addin-civmat)

include(GenerateG1A)
include(Fxconv)
find_package(Gint 2.9 REQUIRED)

add_executable(addin-civmat
  src/main.c
  src/ui.c
  src/ch1.c
  src/ch2.c
  src/ch3.c
  src/ch4.c
  src/ch5.c
)
target_compile_options(addin-civmat PRIVATE -Wall -Wextra -Os)
target_link_libraries(addin-civmat Gint::Gint)

if("${FXSDK_PLATFORM_LONG}" STREQUAL fx9860G)
  # fx-9860G series -> .g1a (icon 30x17)
  generate_g1a(TARGET addin-civmat OUTPUT "CIVMAT.g1a"
    NAME "CIVMAT" ICON assets-fx/icon.png)
elseif("${FXSDK_PLATFORM_LONG}" STREQUAL fxCG50)
  generate_g3a(TARGET addin-civmat OUTPUT "CIVMAT.g3a"
    NAME "CIVMAT" ICONS assets-fx/icon.png assets-fx/icon.png)
endif()
