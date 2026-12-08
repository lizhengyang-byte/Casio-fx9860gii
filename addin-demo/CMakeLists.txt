# 用 [fxsdk build-fx]（或 build-cg）编译；fxsdk 会注入工具链文件和模块搜索路径。
# 参考模板：ethandhunt/fx9860giii-snake（当前 fxSDK + gint 的官方写法）。

cmake_minimum_required(VERSION 3.15)
project(addin-demo)

include(GenerateG1A)
include(GenerateG3A)
include(Fxconv)
find_package(Gint 2.9 REQUIRED)

add_executable(addin-demo src/main.c)
target_compile_options(addin-demo PRIVATE -Wall -Wextra -Os)
target_link_libraries(addin-demo Gint::Gint)

if("${FXSDK_PLATFORM_LONG}" STREQUAL fx9860G)
  # fx-9860G 系列 -> .g1a（图标 30x17）
  generate_g1a(TARGET addin-demo OUTPUT "addin-demo.g1a"
    NAME "DEMO" ICON assets-fx/icon.png)
elseif("${FXSDK_PLATFORM_LONG}" STREQUAL fxCG50)
  # fx-CG 系列 -> .g3a（两个图标：未选中/选中）
  generate_g3a(TARGET addin-demo OUTPUT "addin-demo.g3a"
    NAME "DEMO" ICONS assets-fx/icon.png assets-fx/icon.png)
endif()
