# addin-civmat-chinese —— 土木工程材料双语 Add-in（fx-9860GII）

16 个土木工程材料程序的 Casio 计算器 Add-in，**中文 / English 双语切换**（菜单内按 `F1` 切换）。
中文使用自定义 12px 正文 + 16px 标题字体，英文使用 gint 原生 5×7 字体（21 列 × 8 行）。

## 中英切换

- 默认进入 **中文界面**；在主菜单按 **`F1`** 在 `中文 ⇄ English` 之间切换。
- 菜单、输入提示、计算书（Given→Step→Result 全流程）均随语言即时切换。
- 语言不持久化：每次开机默认中文，需要英文时按一次 `F1` 即可。

## 中文字体方案

- 复用 `addin-soil/tools/gen_font.py` 管线（PIL + 等线 Deng.ttf，2× 超采样 + 最小池化 + 二值化），输出 gint topti 字体。
- 正文 12×12（10 字 × 5 行屏）、标题 16×16（8 字 × 4 行屏），两套字号共存。
- 全部非 ASCII 字符重映射到私用区 U+E000 连续块，反向映射表 `g_zh_map` 二分查找；整套字体仅 2 块。
- 本版字体：ASCII 95 + 汉字/符号 372 = 467 字符，字形 23.7 KiB。

## 源码结构

```
addin-civmat-chinese/
├── CMakeLists.txt        # 产物 CIVMATC.g1a，NAME "CIVMATC"
├── assets-fx/icon.png
├── tools/gen_font.py     # 双字号字体生成（TARGETS=(12,16)），WSL 内运行
└── src/
    ├── font.c / font.h   # 生成字体：g_civ_font12 / g_civ_font16 / g_zh_map
    ├── ui.c / ui.h       # 双语渲染（中文 12px/16px、英文 5×7）、数字输入、计算书分页
    ├── main.c            # 16 项菜单（F1 切语言）
    ├── programs.h
    ├── ch1.c             # 砂细度模数 / 材料性质 / 骨料级配
    ├── ch2.c             # 混凝土配合比 / 施工配合比 / 体积法
    ├── ch3.c             # 水泥强度 / 水泥等级 / 砂浆 / 混凝土强度评定
    ├── ch4.c             # 钢筋拉伸 / 砖等级 / 石材等级 / 钢筋理论质量
    └── ch5.c             # 沥青含量 / 混凝土总碱量
```

## 编译（WSL）

```bash
cd /mnt/c/Users/30353/Desktop/Casio-fx9860gii/addin-civmat-chinese
python3 tools/gen_font.py                  # 已生成 font.c，无需重跑（除非改字体）
/home/lishuzheng/.local/bin/fxsdk build-fx # 编译 CIVMATC.g1a
```

## 计算书规范（16 程序全部统一）

每个程序：`Given(已知)` → `StepNN（公式 → 代入本次数值 → 结果）` → `Result(结论/判定)`。
关键补全：

- `finemod`：三输入模式 + 损失校核 + Mx + 六档分级 + 三区级配 + **平行试验（Mx2/平均/差值 ≤0.2）**；
- `mixratio`：Step01~11 全套（含 **Step10 施工含水换算**、**Step11 每 50kg 水泥用量**、C60 用 1.15 倍 fcu,k）；
- `concqual`：方差法直接 `S=sqrt(S²)`（C 版用 `math.h`，不再“机上 SQRT”）；
- 其余 12 个程序逐项补齐「公式 → 代入 → 结果 → 判定」与单位。

## 自检记录

- `CIVMATC.g1a` 111752 字节；magic `aaacbdaf90889a8d`、类型 `0x0C`、内部名 `@CIVMATC`、文件头大小 == 实际 ✓
- data+bss = 736+4208 = 4944 B（RAM 6KB 预算内，栈余量充足）✓
- 编译零警告（`-Wall -Wextra -Os`）✓
- 三组文档算例数值逐项核对一致（Mx=3.46 粗砂Ⅰ区合格；C30 质量法 1:2.06:3.36；C30 体积法 ΣV=1.0001）✓

## 待办

- 上机实测：`F1` 中英切换、双语计算书翻页、中文 12px/英文 5×7 两种渲染在真机上的排版。
