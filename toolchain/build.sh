#!/usr/bin/env bash
# build.sh — 从源码构建 fx-9860GII Add-in 工具链（sh3eb-elf-gcc）+ gint 运行时，并编译 demo。
#
# 用法（在 WSL2 Ubuntu 里执行，先装好编译依赖，见下方 DEPENDENCIES）：
#   bash build.sh download      # 下载 binutils/gcc/newlib 源码
#   bash build.sh toolchain     # 编译并安装 sh3eb-elf 交叉工具链（约 30-50 分钟）
#   bash build.sh libs          # 编译 fxlibc + OpenLibm + gint（待补）
#   bash build.sh demo          # 编译 addin-demo 并生成 .g1a（待补）
#
# DEPENDENCIES（需要 sudo，只此一次）：
#   sudo apt-get update
#   sudo apt-get install -y build-essential cmake git texinfo flex bison \
#     libgmp-dev libmpfr-dev libmpc-dev
#
# 安装位置：~/casio-sdk/prefix（不污染系统，无需额外 sudo）

set -euo pipefail

ROOT="$HOME/casio-sdk"
SRC="$ROOT/src"
BUILD="$ROOT/build"
PREFIX="$ROOT/prefix"
JOBS="${JOBS:-$(nproc)}"

BINUTILS_VER=2.42
GCC_VER=13.2.0
NEWLIB_VER=4.4.0.20231231

TARGET=sh3eb-elf
export PATH="$PREFIX/bin:$PATH"

mkdir -p "$SRC" "$BUILD" "$PREFIX"

phase_download() {
    echo "==> 下载源码（binutils/gcc/newlib）"
    cd "$SRC"
    [ -f "binutils-$BINUTILS_VER.tar.xz" ] || \
        curl -fL -o "binutils-$BINUTILS_VER.tar.xz" \
        "https://ftp.gnu.org/gnu/binutils/binutils-$BINUTILS_VER.tar.xz"
    [ -f "gcc-$GCC_VER.tar.xz" ] || \
        curl -fL -o "gcc-$GCC_VER.tar.xz" \
        "https://gcc.gnu.org/pub/gcc/releases/gcc-$GCC_VER/gcc-$GCC_VER.tar.xz"
    [ -f "newlib-$NEWLIB_VER.tar.gz" ] || \
        curl -fL -o "newlib-$NEWLIB_VER.tar.gz" \
        "https://sourceware.org/pub/newlib/newlib-$NEWLIB_VER.tar.gz"

    [ -d "binutils-$BINUTILS_VER" ] || tar -xf "binutils-$BINUTILS_VER.tar.xz"
    [ -d "gcc-$GCC_VER" ] || tar -xf "gcc-$GCC_VER.tar.xz"
    [ -d "newlib-$NEWLIB_VER" ] || tar -xf "newlib-$NEWLIB_VER.tar.gz"
    echo "==> 源码就绪"
}

phase_toolchain() {
    echo "==> [1/3] binutils ($TARGET)"
    rm -rf "$BUILD/binutils"
    mkdir -p "$BUILD/binutils"
    cd "$BUILD/binutils"
    "$SRC/binutils-$BINUTILS_VER/configure" \
        --target="$TARGET" --prefix="$PREFIX" \
        --disable-nls --disable-werror --disable-gdb
    make -j"$JOBS"
    make install

    echo "==> [2/3] gcc 核心（仅 C，无 libc）"
    rm -rf "$BUILD/gcc"
    mkdir -p "$BUILD/gcc"
    cd "$BUILD/gcc"
    "$SRC/gcc-$GCC_VER/configure" \
        --target="$TARGET" --prefix="$PREFIX" \
        --enable-languages=c --disable-nls \
        --without-headers --with-newlib \
        --disable-libssp --disable-libquadmath --disable-libgomp \
        --disable-libvtv --disable-libstdcxx --disable-libatomic
    make -j"$JOBS" all-gcc
    make install-gcc

    echo "==> [3/3] newlib（供 libgcc 使用）"
    rm -rf "$BUILD/newlib"
    mkdir -p "$BUILD/newlib"
    cd "$BUILD/newlib"
    "$SRC/newlib-$NEWLIB_VER/configure" \
        --target="$TARGET" --prefix="$PREFIX" --disable-nls
    make -j"$JOBS"
    make install

    echo "==> 回填 libgcc（完整 gcc）"
    cd "$BUILD/gcc"
    make -j"$JOBS" all
    make install

    echo "==> 验证"
    "$PREFIX/bin/$TARGET-gcc" --version
}

phase_libs() {
    echo "==> 编译 fxlibc + OpenLibm + gint（待补，见后续步骤）"
    exit 1
}

phase_demo() {
    echo "==> 编译 demo（待补）"
    exit 1
}

case "${1:-}" in
    download)  phase_download ;;
    toolchain) phase_toolchain ;;
    libs)      phase_libs ;;
    demo)      phase_demo ;;
    all)       phase_download; phase_toolchain; phase_libs; phase_demo ;;
    *) echo "usage: $0 {download|toolchain|libs|demo|all}"; exit 1 ;;
esac
