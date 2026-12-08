#!/usr/bin/env bash
# setup-wsl.sh — 在 WSL2 Ubuntu 里安装 fxSDK（fx-9860GII Add-in 开发环境）。
#
# ⚠️ 前提：本脚本会访问 gitea.planet-casio.com（fxSDK/GiteaPC 的官方仓库）。
#   该站点在当前网络下超时不可达时，脚本会在「克隆 GiteaPC」一步失败。
#   请先确认能访问该站点（开代理/VPN）再运行。
#
# 用法：在 WSL2 Ubuntu 里执行
#   bash setup-wsl.sh
set -euo pipefail

PREFIX="$HOME/.local"
echo "==> [1/3] 安装编译依赖（需要 sudo 密码）"
sudo apt-get update
sudo apt-get install -y \
    build-essential cmake pkg-config git \
    libgmp-dev libmpfr-dev libmpc-dev libppl-dev \
    libusb-1.0-0-dev libcurl4-openssl-dev

echo "==> [2/3] 安装 GiteaPC（Planète-Casio 的包管理器）"
if [ ! -d "$HOME/GiteaPC" ]; then
    git clone https://gitea.planet-casio.com/Lephenixnoir/GiteaPC.git "$HOME/GiteaPC"
fi
cd "$HOME/GiteaPC"
./configure --prefix="$PREFIX"
make -j"$(nproc)"
make install

echo "==> [3/3] 用 GiteaPC 安装 fxSDK（会拉取交叉编译器 + gint + fxlibc，耗时较长）"
export PATH="$PREFIX/bin:$PATH"
giteapc install Lephenixnoir/fxsdk

echo ""
echo "完成。请把下面这行加进 ~/.bashrc 后重新开一个终端："
echo "  export PATH=\"\$HOME/.local/bin:\$PATH\""
echo "然后验证："
echo "  fxsdk --help"
