# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## 这个仓库是什么

Casio fx-9860GII 计算器程序的编写/编译工具集。核心是一个**纯 Python（仅标准库，无第三方依赖）的编译器/打包器** `casio_compile.py`，位于仓库根目录，Windows 上直接 `python casio_compile.py ...` 即可运行。

它把文本源码打包成计算器可直接读取的二进制文件，覆盖三条互不相干的路径：

1. **Casio BASIC 源码 → 程序文件**（`.g1m`/`.g2m`/`.g3m`/`.g1r`/`.g2r`）——自研的 token 编译器
2. **已编译的 SH3/SH4 机器码 → Add-in**（`.g1a`）——只做打包，**不做** C→SH 编译
3. **UTF-8 文本/公式 → e-Activity 文档**（`.g2e`/`.g1e`）——自然显示公式编码

文件格式全部按公开逆向文档实现（Planète-Casio Bible、SimonLothar、Cahute 的 `chars.toml`），并用真实 G1M 文件逐字节核对。关键格式事实：所有文件共享 0x20 字节标准头（magic `"USBPower"` 按位取反后写入）；类型字节 g1m/g1r/g2m/g2r=0x31、g3m=0x75、g1a=0xF3、g1e/g2e=0x49。

## 常用命令

全部在仓库根目录执行：

```bash
# BASIC 源码 -> 主存程序（传到计算器用这个）
python casio_compile.py 源码.txt 输出.g1m 程序名

# 已编译 SH 二进制 -> add-in（仅打包）
python casio_compile.py addin.bin addin.g1a MENU --icon icon.pbm --version 01.00.0000

# UTF-8 文本/公式 -> e-Activity 文档
python casio_compile.py notes.txt PHYS.g2e PHYS

# 查看/校验文件头
python casio_compile.py --dump 文件.g1m

# 自检：逐字节对照真实空程序样本（这是唯一的"测试"）
python casio_compile.py --selftest
```

输出格式由**扩展名**决定；程序名（第三参数）可省略，默认取输出文件名。`.g1r`/`.g2r` 仅供 FA-124 读取、计算器本身不导入；`.g3m` 是 fx-CG/Prizm 格式，fx-9860GII 不导入。

## 架构（`casio_compile.py`，单文件，~1100 行）

文件内部按「一个构建函数 + 一份码表」组织，四条路径共享 `build_standard_header()`：

- **BASIC 路径**：`check_variable_names()`（拦截非法多字母标识符）→ `_split_else_if()`（拆 `Else If` 到两行）→ `_split_trailing_then()`（把行尾 `Then` 拆到行首）→ `tokenize_line()`（关键字最长匹配 → 特殊字符 → ASCII 透传）→ `encode_program()` → `build_basic()`。
- **码表**：`BASIC_TOKEN_MAP`（`If`/`Then`/`IfEnd`/`For`/`While` 等 0xF7xx 双字节 opcode + 函数）、`BASIC_CHAR_MAP`（`→`=0x0E、`◢`=0x0C、算术 `+-×÷` 是非 ASCII 码 0x89/0x99/0xA9/0xB9 等）。这是 Casio fx-9860G 的 FONTCHARACTER 变长编码。
- **g1a 路径**：`build_g1a()` 组一个 0x200 字节头 + 机器码，含 30x17 图标转换（`icon_from_pbm`）和校验计算（`g1a_code_checksum`）。
- **e-Activity 路径**：`_eact_*` 系列函数把轻量 LaTeX 风格标记（`\frac` `\sqrt` `^` `_` `\note` 等）编成自然显示结构码，`build_eact()` 组装容器。
- **验证**：`dump_file()` 打印头字段；`selftest()` 用内置的 `_REF_G1M`/`_REF_G3M` 十六进制样本做逐字节回归。

改任何编码逻辑后，务必跑 `python casio_compile.py --selftest` 确认没破坏已核对的字节。

## Casio BASIC 语法硬约束

写 BASIC 源码前先读 `CASIO_BASIC_STANDARD.md`（依据官方手册整理的权威约束，编译器已把这些规则写死）。最关键的几条：

- **变量只能是单字母 `A`–`Z`**，`M4`/`a4`/`Mx` 等多字母名会编译失败；数据多用 `List 1`–`26`。
- 关键字是 **`IfEnd`**（不是 `EndIf`）；**没有 `ElseIf`**，多分支用 `Else If` 嵌套并逐个补 `IfEnd`。
- 赋值是 `→`，输入是 `"提示"?→A`（`?` 在引号外），显示并暂停是 `◢`。
- 算术运算符在源码里可用 `+-*/`，编译器自动映射成真机的 `+-×÷`。

## 已支持的 vs 未支持的 BASIC 命令

`BASIC_TOKEN_MAP` 只收录了一部分指令。**已支持（且已上机验证）**：`If/Then/Else/IfEnd`、`Lbl/Goto`、`Int(/Intg(/Frac(`、`And/Or/Not`，以及 `BASIC_CHAR_MAP` 里的算术 `+-×÷`、比较 `≤≥<>=≠`、`→`/`◢`/`?`。

⚠️ **真机实测（2026-12）：全仓库只有 `SANDMxZONE.txt` 和 `MIXDESIG/MIXGEN.txt` 能跑通，其余全报 Syntax Error。** 已确认会报错的 token 一律从编译器移除：

- 数学函数 `sin(`/`cos(`/`tan(`/`ln(`/`log(`/`arctan(`/`e^(`（0x81/82/83/85/F75C/93/A5）、`π`(0xD0)、`√`(0x86)
- `Abs(`(0x97)、`RndFix(`(0x7F86)

替代写法（已在 `soil/` 全部程序落地）：三角函数/对数/根号由使用者在机上**算好系数再输入**（查表半自动，如 `tanφ`、`tan(45+φ/2)`、`Nc/Nq/Nγ`、`Ka/Kp`、`log(p2/p1)`）；π 用常数 3.14159；四舍五入用 `Int(100*X+0.5)/100`；差值判断用 `Or`。循环语句 `For/To/Step/Next`、`While/WhileEnd` 目前 `soil/` 也已规避（改用 `Lbl` + 计数器 + `If … Goto`），暂不推荐使用。

**官方手册有但编译器未 token 化**（会当非法标识符拦截，或退化为 ASCII 在真机上出错）：`Do/LpWhile`、`Dsz/Isz`、`Menu`、`Locate`、`Getkey`、`Dim`、`List/Mat/Str`、`Prog`（子程序）、`^`（幂，写 `B*B` 代替）、`arcsin(/arccos(`、以及所有统计/绘图命令。

## Add-in（C）编译 —— 与 Python 编译器完全分离

`addin-demo/` 是基于 [gint](https://gitea.planet-casio.com/Lephenixnoir/gint) 运行时的最小 add-in 示例，用 **fxSDK**（`fxsdk build-fx` → `.g1a`）。它**只能在 Linux / WSL2 Ubuntu 上编译**，Windows 原生不行。

- `addin-demo/setup-wsl.sh`：在 WSL2 里装 fxSDK（装依赖 → GiteaPC → fxSDK）。
- `toolchain/build.sh`：从源码自建 `sh3eb-elf-gcc` 交叉工具链（binutils/gcc/newlib）。**尚未完成**——`libs`/`demo` 阶段还是 `exit 1` 占位。
- `addin-soil/`：土力学 15 个程序的 C 版 Add-in（`src/ch1.c`…`ch5.c`），一个菜单集成全部程序，编译产物 `SOIL.g1a`（已上机前待测）。真实工程的完整 C 版本，公式用 C 标准库 `math.h` 直接算（不再用 BASIC 的查表规避）。

⚠️ **关键坑：fxlibc 的 `dprint("%f")` 默认不打印浮点数**。fxlibc（gint 2.x 的 C 库）为省体积默认**关闭**浮点格式 `%f/%e/%g`，必须先在 `main()` 里调用 `__printf_enable_fp()`（`#include <fxlibc/printf.h>`）启用，否则真机上数值输出是空串/乱码。`addin-soil/src/main.c` 已照此处理。用 `%D`（`__printf_enable_fixed()`）可省约 10-15 KiB，但 `%f` 更不易出错。

⚠️ 已知环境问题：fxSDK/GiteaPC 的仓库托管在 `gitea.planet-casio.com`，当前网络下**超时不可达**（github.com 可达），所以这些安装脚本需要代理/VPN 才能跑通。详见 `addin-demo/README.md`。

## 目录结构

- `casio_compile.py` —— 编译器/打包器（核心，见上）
- `CASIO_BASIC_STANDARD.md` —— Casio BASIC 语法权威参考
- `SANDMxZONE/`、`MIXDESIG/`、`soil/` —— 土木计算程序示例（砂细度模数 GB/T14684、混凝土配合比 JGJ55、土力学 9 个程序 GB/T50123/50145），`.txt` 是源码，`.g1m` 等是编译产物
- `doc/` —— Cahute 项目参考文档（`doc/cahute/chars.toml` 是权威字符码表，`doc/cahute/docs/` 是完整文档树），查 FONTCHARACTER 码先看这里
- `addin-demo/` —— gint add-in 示例（需 fxSDK/Linux）
- `addin-soil/` —— 土力学 15 程序 C 版 Add-in（`fxsdk build-fx` → `SOIL.g1a`）
- `addin-financing/` —— 工程经济学 16 程序 C 版 Add-in（`fxsdk build-fx` → `FINANCE.g1a`，架构同 addin-soil）
- `addin-civmat/` —— 土木工程材料 16 程序 C 版 Add-in（`fxsdk build-fx` → `CIVMAT.g1a`，Step01 分步计算书+计算表）
- `toolchain/` —— 从源码自建交叉工具链（未完成）
- `Project_financing/` —— 工程经济学 16 程序 Casio BASIC 版（对标 soil/，`.txt` 源码 + `.g1m`，幂运算全部用 Lbl 循环乘法机内自算，计算书+计算表输出）
- `CIVMAT/` —— 土木工程材料 16 程序 Casio BASIC 版（Step01 分步计算书+计算表，全部纯算术机内自算，仅标准差需机上 SQRT）
- `addin-civmat-chinese/` —— 土木工程材料中文版 Add-in（`CIVMATC.g1a`，中文字体 12px 正文+16px 标题，gen_font.py 管线生成 font.c，16 程序全中文，前两程序严格按三文档口径）
- `CIVMAT-Chinese/` —— PC 中文计算书生成器（Python 纯标准库：finemod_calc.py 砂细度模数、mixratio_calc.py 混凝土配合比，输出 MD+HTML 详细计算书，examples/ 含三份文档算例留档）
- `.vscode/settings.json` —— 把 CMake 源目录指向 `addin-demo`
