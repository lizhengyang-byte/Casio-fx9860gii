# fx-9860GII Add-in（.g1a）C 开发技术要点

本文档整理用 **fxSDK + gint** 在 WSL2 里开发 Casio fx-9860GII C 版 Add-in（`.g1a`）的完整技术要点，供以后复用。配套文档见 [`addin-install-guide.md`](addin-install-guide.md)（上机安装）。

> 完整可运行示例工程：`addin-soil/`（土力学 **18 程序**，**原生英文 5×7 界面 + 分步计算书 + 重绘图标**，产物 `SOIL.g1a` ≈ 85.5KB）。程序清单/公式与计算书系统设计见 [`soil-addin-technical-notes.md`](soil-addin-technical-notes.md)，使用教程见 [`soil-addin-user-guide.md`](soil-addin-user-guide.md)。中文/自定义字体方案曾实现后按用户要求回退，技术要点仍保留在 §6 供复用。以下结论来自该工程的真机实践（2026-12）。

---

## 0. 总览：三条编译路径要分清

本仓库对 Casio 计算器有**三条互不相干**的产物路径，别混：

| 产物 | 格式 | 编译器 | 说明 |
|------|------|--------|------|
| BASIC 程序 | `.g1m/.g2m/.g3m` | 自研 `casio_compile.py`（纯 Python） | 源码是 Casio BASIC，非 C |
| **C Add-in** | **`.g1a`** | **fxSDK（sh-elf-gcc + gint），仅 Linux/WSL2** | 本文主题 |
| e-Activity 文档 | `.g2e/.g1e` | 自研 `casio_compile.py` | 自然显示公式 |

`.g1a` 是 **SH3/SH4 机器码** + 0x200 字节头。fxSDK 只做「C → SH 编译 + 打包」，本身不碰 BASIC。

---

## 1. 环境（WSL2 Ubuntu + fxSDK）

- **只能在 Linux / WSL2 Ubuntu 编译**，Windows 原生不行（交叉工具链 + gint 内核都是 Linux 的）。
- 官方安装链：GiteaPC → fxSDK（fxsdk/fxconv/fxg1a/fxlink）、sh-elf-binutils、sh-elf-gcc 14.1.0（`--target=sh3eb-elf`）、OpenLibm、fxlibc、gint 2.11.0。
- ⚠️ 仓库托管在 `gitea.planet-casio.com`，**需要代理/VPN 才能装**（github.com 可达但它不可达）。
- 已装好的组件清单、root 免密、PATH 细节见项目记忆 `addin-toolchain-build-status`。

### 可靠的 WSL 调用写法

从 Windows 的 PowerShell/Bash 调 WSL，**一律用 heredoc 喂 stdin**，不要用 `bash -lc "..."`（`$`/`|`/引号会被外层 shell 或 MSYS 路径转换搞坏；`/tmp/...` 作 `wsl.exe` 参数也会被转成 Windows 路径）：

```bash
wsl.exe -d Ubuntu bash -l <<'EOF'
set -e
export PATH="$HOME/.local/bin:$PATH"     # fxsdk/giteapc 装在这里
cd /mnt/c/Users/30353/Desktop/Casio-fx9860gii/addin-soil
fxsdk build-fx
EOF
```

---

## 2. 项目结构与构建

`CMakeLists.txt`（gint 工程的标准三件套）：

```cmake
cmake_minimum_required(VERSION 3.15)
project(addin-soil)

include(GenerateG1A)
include(Fxconv)
find_package(Gint 2.9 REQUIRED)

add_executable(addin-soil
  src/main.c src/ui.c
  src/ch1.c src/ch2.c src/ch3.c src/ch4.c src/ch5.c)

target_compile_options(addin-soil PRIVATE -Wall -Wextra -Os)
target_link_libraries(addin-soil Gint::Gint)

if("${FXSDK_PLATFORM_LONG}" STREQUAL fx9860G)
  generate_g1a(TARGET addin-soil OUTPUT "SOIL.g1a"
    NAME "SOIL" ICON assets-fx/icon.png)        # 图标 30x17 单色
elseif("${FXSDK_PLATFORM_LONG}" STREQUAL fxCG50)
  generate_g3a(TARGET addin-soil OUTPUT "SOIL.g3a"
    NAME "SOIL" ICONS assets-fx/icon.png assets-fx/icon.png)
endif()
```

要点：

- `NAME "SOIL"` 是 **add-in 内部名（8 字符内）**，会变成 g1a 头里的 `@SOIL`。
- `ICON` 给 fx-9860G 用 **30×17 单色 PNG**（见 §7）；fxCG50 的 `ICONS` 要两张（选中/未选中态）。
- 每个新增 `.c` 都要加进 `add_executable`，否则符号找不到。
- `src/font.c`（中文字体）已从构建移除、成为休眠参考——恢复中文界面时把它加回 `add_executable` 并在 `main.c` 里 `dfont()`（见 §6）。
- 产物在项目根目录 `SOIL.g1a`。查段大小：`sh-elf-size build-fx/addin-soil`（text=flash 代码+.rodata、data+bss=RAM）。

### 程序/菜单骨架

```c
/* programs.h */
typedef void (*prog_func_t)(void);
typedef struct { const char *name; prog_func_t func; } menu_item_t;

/* main.c */
#include <gint/display.h>
#include <gint/keyboard.h>
#include <gint/keycodes.h>
#include <fxlibc/printf.h>
#include "ui.h"
#include "programs.h"

int main(void) {
    __printf_enable_fp();      // 必须，见 §4
    for (;;) {
        dclear(C_WHITE);
        /* 画菜单、getkey() 上下选择、EXE 调 menu[sel].func() */
        key_event_t ev = getkey();
        int k = ev.key;        // KEY_EXE / KEY_UP / KEY_DOWN / KEY_EXIT ...
    }
}
```

每个程序写成 `void foo(void)`：循环「输入 → 计算 → 出计算书 → EXE 重算 / EXIT 回菜单」。

---

## 3. gint 显示/输入基础

- 屏幕 **128×64 单色**，颜色只有 `C_WHITE`/`C_BLACK`（+ `C_INVERT`）。
- 文本：`dtext(x,y,fg,str)`、`dprint(x,y,fg,fmt,...)`（内部走 printf）、`dtext_opt(x,y,fg,bg,halign,valign,str,size)`（size=字节数，画非 NUL 结尾段用）。
- 图形：`dclear(C_WHITE)`、`drect(x1,y1,x2,y2,color)`、`dline`、`dpixel`；**改完必须 `dupdate()`** 才会推屏。
- 输入：`getkey()` 返回 `key_event_t`，`.key` 是 `KEY_0..KEY_9`、`KEY_DOT`、`KEY_NEG`、`KEY_EXE`、`KEY_DEL`、`KEY_ACON`、`KEY_EXIT`、`KEY_MENU`、`KEY_UP/DOWN`。
- 字体：`dfont(font_t*)` 设默认字体，`dtext_utf8_next()` 内部按 UTF-8 解码，`dfont_glyph_index(font, cp)` 查码点 → 字形号。
- 默认字体 fx-9860G 是 5×7；要显示中文必须换自定义字体（§6）。

---

## 4. ⚠️ 关键坑 1：`%f` 默认不打印浮点

fxlibc（gint 2.x 的 C 库）为省体积**默认关闭** `%f/%e/%g` 浮点格式化。不启用的话，`dprint("%f", x)` / `snprintf("%f")` 在真机上输出**空串/乱码**（在 gint 模拟器上可能正常，极具迷惑性）。

**解法**：`main()` 第一行调用（`#include <fxlibc/printf.h>`）：

```c
__printf_enable_fp();
```

- 替代方案 `__printf_enable_fixed()`（`%D` 定点）可再省 ~10-15 KiB，但 `%f` 更不易错，默认用 `%f`。
- 注意 `snprintf`/`vsnprintf` 也走同一开关——只要程序里**任何** `%f` 都要先启用。
- 判断它是否生效：编译后二进制体积明显变大（`___printf_format_eEfFgG` 被链进来了），可 `nm`/体积对比确认。

---

## 5. ⚠️ 关键坑 2：RAM 极紧张（静态数组要精简）

fx-9860GII add-in 的 gint 链接脚本把 **`ram` 区限定在 ~6.5KB**（含 gint 运行时内核的 bss）。当前 SOIL 工程：

```
   text    data     bss
  84200     736    3888        # data+bss ≈ 4.6KB，只剩 ~1.8KB 余量
```

踩过的坑：加计算书缓冲 `char[64][40]`（2560B）+ 折行指针数组 `2048B` 后，链接报：

```
ld: addin-soil section `.bss' will not fit in region `ram'
ld: region `ram' overflowed by 832 bytes
```

**规则**：

1. **所有静态数组能省则省**；大缓冲区优先算着用，别一次全存。
2. 折行/派生信息**每帧即时计算**，不要为省 CPU 存静态数组（CPU 反而宽裕）。
3. 加功能前先 `sh-elf-size build-fx/addin-soil` 看 `data+bss`。
4. `const` 数组（字体位图、码表）落在 `.rodata` = **flash**，不占 RAM，放心大；只有非 const 的全局/静态才占 RAM。

---

## 6. ⚠️ 关键坑 3：中文字体（自定义 topti 字体）

fx-9860G 默认字体没有中文字形，要自建字体。整套方案在 `addin-soil/src/font.{h,c}` + `tools/gen_font.py`。

> ⚠️ **当前 SOIL 已回退为原生英文界面**（gint 5×7 字体、纯 ASCII，布局 21 列×8 行）。本章中文/自定义字体方案已从构建中移除（`src/font.c` 不在 CMakeLists、main.c 不再 `dfont`）。技术要点保留在此，仅作以后需要中文/符号界面时复用。

### 6.1 gint `font_t` 精确结构（`<gint/display.h>`，`GPACKED(4)`）

```c
typedef struct {
    char const *name;
    uint bold:1, italic:1, serif:1, mono:1, :3, prop:1;  // 形状标志
    uint8_t line_height;   // 行高
    uint8_t data_height;   // 字形高
    uint8_t block_count;   // Unicode 块数，⚠️ uint8_t，最多 255
    uint32_t glyph_count;  // 字形总数
    uint8_t char_spacing;
    uint :24;
    struct { uint start:20; uint length:12; } *blocks;  // 块表
    uint32_t *data;        // 字形位图（按 glyph 顺序）
    union {
        struct { uint16_t width; uint16_t storage_size; };       // 等宽
        struct { uint16_t *glyph_index; uint8_t *glyph_width; }; // 比例
    };
} GPACKED(4) font_t;
```

- 块表每条 `start`（块首码点，20 位）+ `length`（块内连续字符数，12 位），在 uint32 里打包为 **`(start << 12) | length`**（大端位域高位在前）。
- 字形位图：**MSB 优先、行优先、32 位对齐**。12×12 每字形 `storage_size = (12*12+31)>>5 = 5` longword（20 字节）。
- `char_spacing` 语义：总宽 `= (width+spacing)*n - spacing`；设 `char_spacing=0` 则 10 个 12px 字正好 120px（满屏）。

### 6.2 核心问题：`block_count` 是 uint8_t（≤255）

散落的汉字每个都自成一个 Unicode 块（`start` 各不相同），300+ 个汉字 → 300+ 块，**超过 255 上限**，编译时 `block_count` 被截断（报 `unsigned conversion ... changes value from 321 to 65`），字体错乱。

**解法：把所有非 ASCII 字符重映射到私用区一个连续块**（`U+E000..`），ASCII 保持真实码点：

- 最终整个字体只有 **2 个块**：`[0x20, 95]`（可打印 ASCII）+ `[0xE000, N]`（N 个非 ASCII）。
- 字形顺序 = ASCII（95）→ 非 ASCII（按真实码点升序）。所以私用区字符 `U+E000+i` 对应字形号 `95+i`，对应真实码点 `g_zh_map[i]`。
- 运行时把 UTF-8 中文查 `g_zh_map`（真实码点**升序**数组）得索引 `i`，重编码成 `U+E000+i` 再交给 `dtext`（gint 内部按 UTF-8 解码）。

### 6.3 渲染管线（`tools/gen_font.py`）

1. 扫 `src/*.c,*.h` 里所有非 ASCII 字符（中文/希腊字母/数学符号，**含注释里的**）。
2. PIL + 等线 `Deng.ttf`（`/mnt/c/Windows/Fonts/Deng.ttf`，GB18030 全字符）2× 超采样渲染 24px，再降采样到 12px。
3. **降采样必须用「最小池化」**：每个 2×2 块取最深色像素。NEAREST 会漏奇数位置细笔画、LANCZOS/BOX 会把细笔画平均成浅灰——「一」「二」「.」「_」都会消失。
4. 阈值 128 二值化，MSB 优先导出位图。
5. 输出 `src/font.c`：`g_soil_blocks`/`g_soil_data`/`g_zh_map`/`g_zh_count`/`g_soil_font`。

**再生成**：`python3 tools/gen_font.py`（改过源码里的中文字符后要重跑，让新字符进字体）。

### 6.4 运行时重映射（`ui.c`）

**不要用 `dtext/dprint` 直接打中文**——字体里存的是私用区码点，直接打会错乱。必须走封装：

```c
/* 查 g_zh_map 得私用区索引 i，把 UTF-8 中文重编码为 U+E000+i */
static int zh_remap(uint8_t *dst, const uint8_t *src, int n);
void zh_text(int x, int y, int fg, const char *str);                 // NUL 结尾
void zh_print(int x, int y, int fg, const char *fmt, ...);           // vsnprintf 后 zh_text
```

- ASCII（<0x80）原样透传；非 ASCII 查表重映射。
- 字体里没有的字形（如 `⁵` U+2075，等线缺）会渲染成空白——**先用 ASCII 替代**（`R⁵` → `R^5`）。

### 6.5 字号/布局约定

**当前 SOIL 用 gint 原生 5×7 字体**：`char_spacing=1`（每字符 6px）、`line_height=8` → **21 列 × 8 行**。网格宏：

```c
#define COLS 21
#define ROWS 8
#define ROW_Y(r) (8*(r))
#define COL_X(c) (6*(c))
```

（中文方案曾用 12×12 等宽 + `char_spacing=0` → 10 列 × 5 行，120×60px；已回退。）

---

## 7. 图标（30×17 单色）

- fx-9860G 图标 **30×17 单色**；fxCG50 需要两张。放 `assets-fx/icon.png`，`generate_g1a` 的 `ICON` 指向它。
- 用 PIL 生成（`tools/gen_icon.py`），`Image.new("1", (30,17), 1)` 1-bit 模式 + `ImageDraw.line` 画线稿；fxconv 能直接转。
- 设计要点：小尺寸下**粗线条、大色块**才清晰；纯线稿比复杂纹理易读。SOIL 用「路堤（梯形）+ 分层地基」表达土力学主题。
- 验证：纯文本环境看不到图，可把位图打成 ASCII（`#`/`.`）预览核对形状。

---

## 8. UI 模式（输入 + 分步计算书）

### 8.1 数字输入（`input_number`）

```
dclear; 画提示行(prompt) / 缓冲行(数字+光标"_") / 提示行("DEL=Del  AC=Clear" "EXE=OK"); dupdate
getkey 循环：
  KEY_EXIT→取消返回  KEY_EXE→parse_number(buf) 返回
  KEY_ACON→清空  KEY_DEL→退格  KEY_NEG→切正负  KEY_DOT→加小数点  数字→追加(限长)
```

要点：输入是**字符缓冲 + 光标**，不是即时数值；`parse_number()` 最后统一解析（处理 `-`、`.`）。原生 5×7 字体限长 `MAX_INPUT=16`（21 列宽留光标位）。

### 8.2 分步计算书（`report_begin/report_add/report_show`）

满足「输入 → 计算 → 出具计算书（公式→代入→结果）」：

```c
report_begin();                              // 清缓冲
report_add("1) Dry density rd");
report_add("rd=r/(1+w)");
report_add("=%.2f/(%.2f)", rho, 1.0+w);     // 代入
report_add("=%.3f g/cm3", rhod);            // 结果
report_show();                               // UP/DN翻页 EXE重算 EXIT回菜单
```

- 缓冲：`char report_buf[REPORT_MAX][REPORT_LEN]`（SOIL 用 48×40，见 §5 RAM 限制）。
- 显示：每逻辑行按 **COLS(21) 个 ASCII 字符折行**（`dtext_opt` 的 `size` 画字节段），右缘画滚动条，`UP/DN` 翻页；提示行放第 6、7 行。
- 折行信息**每帧即时算**（`line_rows()`/`row_span()` 按 `strlen`/21 求第 r 行的字节区间），不存静态数组。
- 计算书的**规范结构**（`Given` → 编号 `Step N`（公式→代入→结果）→ `Result`）与 18 个程序公式见 [`soil-addin-technical-notes.md`](soil-addin-technical-notes.md) §2–§3。

---

## 9. g1a 头格式与自检

`.g1a` = **0x200 字节头 + 机器码**，头关键字段（与 `.g1m` 共享 0x20 标准头）：

| 偏移 | 字段 | 值（SOIL） |
|------|------|-----------|
| 0x00 | magic | `aa ac bd af 90 88 9a 8d`（`"USBPower"` 按位取反） |
| 0x08 | 类型字节 | `0x0C`（`0xF3 ^ 0xFF`，g1a） |
| 0x20 | 内部名 | `@SOIL`（`@` + NAME，8 字符） |
| 0x1D4 | 显示名 | 菜单里显示的名字 |
| 0x1F0 | 文件大小 | 大端 uint32，= 实际文件字节数 |

自检脚本（一行核对头）：

```python
import struct
b = open("SOIL.g1a","rb").read()
assert b[:8] == bytes.fromhex("aaacbdaf90889a8d")
assert b[8] == 0x0c
assert struct.unpack(">I", b[0x1f0:0x1f4])[0] == len(b)
```

---

## 10. 排查清单

| 现象 | 原因 | 解决 |
|------|------|------|
| 真机上数值输出空串/乱码 | `%f` 未启用 | `main()` 首行 `__printf_enable_fp()` |
| `region 'ram' overflowed by N bytes` | 静态数组太多 | 精简静态缓冲、派生信息即时算、看 `data+bss` |
| `unsigned conversion ... 321 to 65` | 中文字体块数 >255 | 非 ASCII 重映射到私用区单块（§6.2） |
| 中文显示成空白/错乱 | 直接 dtext 打中文 | 走 `zh_text`/`zh_print` 重映射 |
| 某些符号（如 `⁵`）空白 | 字体缺该字形 | 换 ASCII 写法（`R^5`） |
| `-` 这类细笔画消失 | 降采样把细笔画平均掉了 | 用最小池化降采样 |
| 复制 .g1a 报 "Invalid Type" | 装进了主内存 | 装到存储内存（见 install 文档） |

---

## 附：文档 / 记忆索引

- 上机安装步骤：[`addin-install-guide.md`](addin-install-guide.md)
- SOIL 程序清单/公式 + 计算书系统设计：[`soil-addin-technical-notes.md`](soil-addin-technical-notes.md)
- SOIL 使用教程：[`soil-addin-user-guide.md`](soil-addin-user-guide.md)
- 工具链安装状态、fxlibc %f、RAM 限制：项目记忆 `addin-toolchain-build-status`
- gint 权威文档：fxSDK sysroot 头文件 `.../include/gint/display.h`（`font_t`、`dtext_opt`、`dfont_glyph_index` 等都在里面有详尽注释）
