# addin-demo — fx-9860GII 原生 Add-in（g1a）示例

一个最小的 Casio fx-9860GII 原生 Add-in 示例，基于 [gint](https://gitea.planet-casio.com/Lephenixnoir/gint) 运行时。
功能：清屏显示标题 → 主循环读取按键并回显按键码 → 按 **EXIT** 退出。

## 目录结构

```
addin-demo/
├── CMakeLists.txt        # fxSDK + gint 的构建脚本
├── src/
│   └── main.c            # 示例程序
└── assets-fx/
    └── icon.png          # 30x17 图标（fx-9860G 系列）
```

## 环境要求

要编译 Add-in，需要 **fxSDK**（一套命令行工具 + 交叉编译工具链），它包含：

| 组件 | 作用 |
|---|---|
| `sh-elf-gcc` | SuperH（SH3/SH4）交叉编译器 |
| `gint` | Add-in 运行时库（显示、键盘、定时器等） |
| `fxlibc` | 为计算器裁剪的 C 标准库 |
| `fxgxa` / `fxsdk` | 生成 .g1a/.g3a 的命令行工具 |

fxSDK 官方支持 **Linux / WSL2 Ubuntu / macOS**。

## 环境安装（WSL2 Ubuntu）

> ⚠️ fxSDK 的官方仓库与工具链托管在 `gitea.planet-casio.com`。该服务器在当前网络下**超时不可达**（github.com 可达），因此下面的自动安装需要能访问该站点（例如开启代理/VPN）才能跑通。

一键脚本（已放到本目录）：

```bash
bash setup-wsl.sh
```

脚本做了三件事：装编译依赖 → 装 GiteaPC 包管理器 → 用 GiteaPC 安装 fxSDK。

## 编译

```bash
cd addin-demo
fxsdk build-fx        # 生成 addin-demo.g1a（fx-9860G 系列）
# fxsdk build-cg      # 生成 .g3a（fx-CG 系列）
```

## 传到计算器

- 把 `addin-demo.g1a` 用 FA-124 / 传输工具传到 fx-9860GII 的存储内存，主菜单会多出一个 `DEMO` 图标，进去即可运行。
- fxSDK 也提供 `fxsdk send-fx`（需安装 p7 传输工具）。

## 与 001.py 的关系

`001.py` 里的 g1a 只是**打包器**：把 fxSDK 已经编译好的 SH 机器码二进制包成 `.g1a`。它不做 C→SH 编译。

```
C 源码  --(fxsdk/gcc-sh 编译)-->  SH 机器码  --(001.py 打包)-->  .g1a
                                 （fxgxa 也会自动做这一步）
```

也就是说，用 `fxsdk build-fx` 一条命令就得到 `.g1a` 了；`001.py` 的 g1a 路径是给「已有 objcopy 出来的原始二进制」用的替代方案。
