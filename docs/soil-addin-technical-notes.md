# SOIL 土力学 Add-in 开发技术要点

本文沉淀 **`addin-soil/SOIL.g1a`**（Casio fx-9860GII 土力学计算 Add-in）从立项到「分步计算书」改造完成的全过程技术要点。配套文档：[`addin-install-guide.md`](addin-install-guide.md)（上机安装）、[`addin-development-guide.md`](addin-development-guide.md)（fx-9860GII C 开发的通用环境/坑）、[`soil-addin-user-guide.md`](soil-addin-user-guide.md)（程序使用教程）。

> 当前产物：`addin-soil/SOIL.g1a` = **85456 字节**（`sh-elf-size`：text=84200 / data=736 / bss=3888），**18 个程序**集成在单个菜单 Add-in，**纯英文原生界面 + 分步计算书**，无中文、无自定义字体。

---

## 1. 项目全貌

| 项 | 值 |
|----|----|
| 运行环境 | fx-9860GII，gint 2.11.0 + fxlibc，交叉编译目标 `sh3eb-elf` |
| 界面语言 | **英文 ASCII**（gint 原生 5×7 字体，无中文/希腊/Unicode 符号） |
| 屏幕网格 | 128×64 单色 → **21 列 × 8 行**（`COL_X(c)=6c`，`ROW_Y(r)=8r`） |
| 程序数 | **18 个**，按教材章节顺序排成单层菜单 |
| 交互模式 | 菜单选程序 → 逐项输入参数 → 出具分步计算书 → EXE 重算 / EXIT 回菜单 |

源码结构：

```
addin-soil/
├── CMakeLists.txt          # gint 标准工程：src/*.c → addin-soil → SOIL.g1a
├── assets-fx/icon.png      # 30×17 单色图标（路堤+分层土）
├── SOIL.g1a                # 构建产物（85456 字节）
├── src/
│   ├── main.c              # 菜单 + __printf_enable_fp()
│   ├── ui.h / ui.c         # 输入/显示/计算书缓冲（report_begin/add/show）
│   ├── programs.h          # 18 个 void foo(void) 声明 + menu_item_t
│   ├── ch1.c               # 1–5  土的物理性质与分类
│   ├── ch2.c               # 6–8  土中应力
│   ├── ch3.c               # 9–10 土的变形
│   ├── ch4.c               # 11–13 抗剪强度与承载力
│   ├── ch5.c               # 14–18 土压力、边坡、基础尺寸
│   ├── font.c / font.h     # 休眠的中文/符号字体参考（已从构建移除，见 §5）
│   └── tools/gen_*.py      # 图标/字体生成脚本
```

每章一个 `.c`，每个程序一个 `void foo(void)`，内部结构统一为：

```
for (;;) {
    读模式/参数（input_number，EXIT 时 return 回菜单）
    计算
    report_begin();  report_add(...) × N;   // 出计算书
    if (!report_show()) return;             // EXE=重算  EXIT=回菜单
}
```

---

## 2. 计算书（report）系统 —— 本次改造的核心

### 2.1 规范结构：Given → Step → Result

用户明确要求「计算书反映出正确规范的求解步骤，可当计算书誊抄」。落到代码的固定范式：

```
首行            ：程序名（如 "Three-Phase Relations"）
Given:          ：本次输入参数，逐项带单位（如 "w=20.0%  r=1.900"）
Step N: <标题>   ：编号步骤
  <公式>          ：纯公式，无数字（如 "rd=r/(1+w)"）
  =<代入值>       ：本次数值代入（如 "=1.900/(1+0.200)"）
  =<结果><单位>    ：该步结果（如 "=1.583 g/cm3"）
...
Result:         ：最终答案 / 判定（SAFE/FAIL、密实度、压缩性分级等）
```

每条 `report_add` 占缓冲一行；一个步骤通常 3–4 行（标题 + 公式 + 代入 + 结果）。判定类程序（压实度、极限平衡、边坡）的 `Result` 直接给 `PASS/FAIL`、`SAFE/FAIL`。

### 2.2 缓冲区与折行（RAM 约束的产物）

```c
#define REPORT_MAX 48     /* 最多 48 条 report_add，超出静默截断 */
#define REPORT_LEN 40     /* 每行 40 字节 */
static char report_buf[REPORT_MAX][REPORT_LEN];   /* 48×40 = 1920 B，在 .bss */
```

- **行数硬上限 48**：`report_add` 超过 48 直接丢弃。这是 RAM 决定的——见 §4，不能再加。
- **显示折行**：每逻辑行按 **21 个 ASCII 字符**折行（`line_rows() = ceil(len/21)`）；`report_show()` 一次显示 6 个可见行 + 右缘滚动条。
- **折行信息每帧即时计算**（`row_span()` 按 `strlen` 现算第 r 行字节区间），**不存静态数组**——曾因存折行指针数组多出 2048 B 导致 `ram overflowed by 832 bytes`。
- 显示用 `dtext_opt(..., size=nbytes)` 画非 NUL 结尾的字节段（折行切出来的行不以 `\0` 结尾）。

### 2.3 行数预算（分层程序的写法）

48 行硬上限逼出的两套写法：

1. **非分层程序**：正常「每步公式+代入+结果」三行式，最多的（三相指标 6 步 + Given 4 行 + Result 3 行）约 30 行，安全。
2. **分层程序**（自重应力 / 沉降 / 分层土压力）层数可达 20，若逐层重复公式会 67–87 行、超限。解法：**公式只列一次 + 逐层只写「代入+结果」一行**。

   例（自重应力含水模式，n=20 恰好 47 行）：

   ```
   Step 1: Formulas
   u=gw*(z-hw), s'=s-u        ← 公式只列一次
   L1 g=18.0 h=2.00           ← 逐层参数
   z=2.00 s=36.00 u=0.00 s'=36.00   ← 逐层结果（一行四值）
   L2 ...  （共 2 行/层 × 20 层 = 40 行）
   Result: s'(bottom)=...
   ```

   沉降分层模式（Es / a·e）逐层只写 `S%d=<代入>` + `=<结果>` 两行；n=20 时 2 行/层 + 头部 4 行 = 44 行，仍在 48 内。

---

## 3. 18 个程序与公式清单

菜单顺序即教材顺序。凡涉及查表的系数（承载力 Nc/Nq/Nγ、角点系数 αc、Taylor 稳定数 Ns、土压力系数 K 的"手输"模式）由用户在机上查表后输入——这是与 BASIC 版一致的「查表半自动」约定。

| # | 菜单名 | 函数 | 输入 | 核心公式 | 输出/判定 |
|---|--------|------|------|----------|-----------|
| 1 | Soil Phase | `soilprop` | w%、ρ、Gs | ρd=ρ/(1+w)；e=Gs/ρd−1；n=e/(1+e)；Sr=w·Gs/e；ρsat=(Gs+e)/(1+e)；ρ′=(Gs−1)/(1+e) | ρd,e,n,Sr,ρsat,ρ′ |
| 2 | Atterberg Limits | `plastic` | wL%、wP%、w% | Ip=wL−wP；IL=(w−wP)/Ip | 状态：hard/stiff/plastic/soft/liquid |
| 3 | Compaction | `compact` | ρ、w%、ρdmax、K0% | ρd=ρ/(1+w)；K=ρd/ρdmax×100% | K≥K0 → PASS / FAIL |
| 4 | Soil Class | `soilcls` | P0.075%；细粒→Ip，粗粒→P2% | 粗细粒判定 → 按 Ip 或 砾/砂 占比 | CLAY/silty clay/SILT/gravel/sand |
| 5 | Rel. Density | `reldens` | emax、emin；mode2 加 Gs、ρd | (mode2) e=Gs/ρd−1；Dr=(emax−e)/(emax−emin)×100% | dense/medium/loose |
| 6 | Self Weight | `selfwt` | mode、层数 N、γi、hi；(水)hw | 总：σcz=Σγi·hi；水：u=γw(z−hw)，σ′=σ−u | 各层 σ、u、σ′，底部 σ′ |
| 7 | Base Pressure | `baseprs` | F、G、A；(偏心)M、b、l；γ、d | p=(F+G)/A；e=M/(F+G)；e≤l/6：p±6M/(bl²)；e>l/6：pmax=2(F+G)/(3b(l/2−e))；p0=p−γd | p0（净压力） |
| 8 | Add. Stress | `addstr` | mode1 P,z,r；mode2 αc,p0；mode3 L,B,z,p0 | 点：σz=3Pz³/(2πR⁵)；角点：σz=αc·p0；αc=(1/2π)[atan(LB/zR)+LBz/R(1/(L²+z²)+1/(B²+z²))] | σz |
| 9 | Compressibility | `comprs` | e1、e2、p1、p2(MPa) | a=(e1−e2)/(p2−p1)；Es=(1+e1)/a；Cc=(e1−e2)/lg(p2/p1) | a,Es,Cc + 压缩性分级 low/medium/high |
| 10 | Settlement | `settle` | 4 模式（见下） | Es 分层：Si=Δp·h/Es；a·e：Si=a·Δp·h/(1+e)；规范：S=ψs·Σ(Δp·h/Es)；超固结：S=H/(1+e0)·[Ce·lg+ Cc·lg] | 沉降量（mm） |
| 11 | Shear Strength | `shear` | 3 模式 | Coulomb：τf=c+σtanφ；两点：tanφ=(τ2−τ1)/(σ2−σ1)，c=τ1−σ1tanφ；有效：σ′=σ−u，τf=c′+σ′tanφ′ | c、φ、τf |
| 12 | Limit Equil. | `limiteq` | mode1 s3,c,φ；mode2 s1,s3,c,φ | T=tan(45+φ/2)；σ1f=σ3T²+2cT | σ1f / 校验 SAFE·FAIL |
| 13 | Bearing Cap. | `bearing` | c,γ,d,Nc,Nq；(Terz)B,Nγ | q=γd；Prandtl：qu=cNc+qNq；Terzaghi：+0.5γBNγ | qu |
| 14 | Bearing Corr. | `bearcorr` | fak,ηb,ηd,γ,γm,d；(解宽)Nk | fa=fak+ηb·γ(b−3)+ηd·γm(d−0.5)；解条形宽 b（二次方程 + b<3/[3,6]/b>6 分段） | fa / b |
| 15 | Earth Pressure | `earthp` | mode1 γ,h,φ,类型；mode2 K,γ,h | K0=1−sinφ；Ka=tan²(45−φ/2)；Kp=tan²(45+φ/2)；p0=Kγh；E=½Kγh² | E |
| 16 | Layered Earth | `earthlay` | 类型、N、q、γi,φi,ci,hi、hw | 分层朗肯：每层 K、σv′(含超载+地下水)、u、pa，黏聚项 ∓2c√K，拉力区截断，E=Σ，作用点 y=M/E | 总推力 E、作用点 y |
| 17 | Slope Stability | `slope` | 3 模式 | 无黏性：Fs=tanφ/tanβ；平面：Fs=(cL+Wcosβtanφ)/(Wsinβ)；Taylor：Hc=c/(γNs)，Fs=c/(γHNs) | Fs + SAFE/FAIL |
| 18 | Footing Size | `footing` | Fk、fa、γ、d、l | A=Fk/(fa−γd)；b=A/l | b |

**settle 四模式**（#10）：

| 模式 | 输入 | 公式 | 备注 |
|------|------|------|------|
| 1 = Es | N 层，每层 h、Δp、Es | Si=Δp·h/Es | Δp kPa、h m、Es MPa → 结果即 mm |
| 2 = ae | N 层，每层 h、Δp、a、e1 | Si=a·Δp·h/(1+e1) | a 1/MPa |
| 3 = nm | ψs、N 层，每层 h、Δp、Es | S=ψs·Σ(Δp·h/Es) | 规范法经验系数 |
| 4 = OC | H、e0、Ce、Cc、pc、σ0、Δσ | 三情形：σ0+Δσ≤pc 再压缩 / σ0≥pc 正常 / 分界分两段 | 用 Ce 或 Cc 分段 |

---

## 4. ⚠️ 三个关键约束（不可再犯）

### 4.1 RAM 只有 ~6.5KB（含 gint 内核）

gint 链接脚本 `ram (rw): o = 0x08100200, l = 6k`。当前 `bss=3888 + data=736 ≈ 4.6KB`，**只剩 ~1.8KB 是栈**。所以：

- `report_buf[48][40]`（1920 B）已接近极限，**REPORT_MAX 不能加到 64**（加就 `ram overflowed`）。
- 更丰富的计算书文本放进 **`.text`（flash，500KB 富余）**——即**字面量字符串**写进 `report_add("...")` 的格式串里，而不是增大静态缓冲。
- 分层程序的局部数组（`double h[20]` 等）在栈上：settle 里 5 个 20-double 数组 ≈ 800 B 栈，已在极限内；**别再加大层数上限或堆更多局部大数组**。
- 加功能前先 `sh-elf-size build-fx/addin-soil` 看 `data+bss`。

### 4.2 `%f` 默认不打印浮点

fxlibc 为省体积默认关 `%f/%e/%g`，必须在 `main()` 首行：

```c
#include <fxlibc/printf.h>
__printf_enable_fp();
```

`dprint` / `snprintf` / `vsnprintf`（`report_add` 内部）走同一开关。真机表现为**数值输出空串/乱码**（模拟器上可能正常，极具迷惑性）。

### 4.3 纯英文 ASCII + 21×8 网格

用户明确回退掉了中文/自定义字体方案，现用 gint 原生 5×7 字体：

- 界面/计算书**只允许 ASCII**，公式里幂用 `^2`、乘用 `*`、`%` 要写成 `%%`（printf 转义）。
- 21 列宽要求：`report_add` 的格式串 + 最长数值必须 ≤ 40 字节（REPORT_LEN），单行可折但每行 ≤ 21 字符。
- 菜单项名 ≤ 19 字符（留 `"> "` 前缀 + 21 列）。

---

## 5. 休眠的中文字体方案（仅作复用参考）

`src/font.c` / `font.h` / `tools/gen_font.py` 仍在磁盘，但已从 `CMakeLists.txt` 移除、`main.c` 不 `dfont()`。技术要点（若以后要中文界面）：非 ASCII 字用 PIL+等线 **最小池化**降采样渲染；因 gint `font_t.block_count` 是 uint8_t（≤255 块），散落汉字须重映射到私用区 `U+E000..` 单块，运行时查 `g_zh_map`（真实码点升序）重编码再 `dtext`；缺字形（如 ⁵）用 `^5` 替代。完整方案见 [`addin-development-guide.md`](addin-development-guide.md) §6。

---

## 6. 数值验证记录（曾用具体算例核对公式正确性）

| 程序 | 算例 | 手算/图表对照 |
|------|------|----------------|
| addstr 角点系数 | 2×2 方形中心点、z=2m（即 1×1 角点 ×4） | αc≈0.336，与标准角点系数表一致 |
| earthlay c=0 | 单层主动土压力 | E=½Kaγh²、作用点 y=h/3 ✓ |
| earthlay 黏性土 | 单层 c=10, γ=18, φ=30, h=5（主动） | z0=2c/(γ√Ka)=1.9245m；E=28.38 kN/m；y=1.025m（自基底）✓（张力裂缝三角形质心 `zc=z0+2t/3`，不是 `z0+t/3`） |
| bearcorr 解条形宽 | fak=200, ηb=0.3, ηd=1.6, γ=18, γm=18, d=1.5, Nk=300 | b=1.487m ✓ |
| settle / selfwt 行数 | n=20 层 | report_add 总数 ≤ 47，不超 48 硬上限 |

---

## 7. 构建与验证工作流

```bash
wsl.exe -d Ubuntu bash -l <<'EOF'
set -e
export PATH="$HOME/.local/bin:$PATH"
cd /mnt/c/Users/30353/Desktop/Casio-fx9860gii/addin-soil
fxsdk build-fx          # 生成 SOIL.g1a
sh-elf-size build-fx/addin-soil   # 看 text/data/bss
EOF
```

头自检（magic / 类型 / 内部名 / 大小字段）：

```python
import struct
b = open("SOIL.g1a","rb").read()
assert b[:8] == bytes.fromhex("aaacbdaf90889a8d")   # "USBPower" 取反
assert b[8] == 0x0c                                  # g1a 类型字节
assert struct.unpack(">I", b[0x1f0:0x1f4])[0] == len(b)  # 大端大小字段
```

---

## 8. 与仓库其它文档的关系

- [`addin-development-guide.md`](addin-development-guide.md)：fx-9860GII C 开发的**通用**环境/坑（fxSDK 安装、gint 显示、g1a 头、排查表）。
- [`addin-install-guide.md`](addin-install-guide.md)：`.g1a` 上机安装（存储内存、SD 卡、fragmentation error）。
- [`soil-addin-user-guide.md`](soil-addin-user-guide.md)：**本程序的使用教程**（面向使用者，不含实现）。
- 项目记忆：`addin-toolchain-build-status`（环境进度）、`calc-report-convention`（计算书结构约定）。
