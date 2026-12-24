# Casio fx-9860GII 工程计算程序集

面向 **Casio fx-9860GII**（fx-9860G 系列）的工程计算程序仓库，包含 **Casio BASIC 程序**
（`.g1m`，导入主内存）与基于 [gint](https://gitea.planet-casio.com/Lephenixnoir/gint) 的
**C 语言 Add-in**（`.g1a`，装入存储内存）。覆盖土力学、土木工程材料、工程经济学等计算，
所有程序采用统一流程：**输入参数 → 计算 → 分步计算书（公式 → 代入 → 结果 → 判定）**。

## 目录结构

| 目录 / 文件 | 内容 |
|---|---|
| `addin-soil/` | 土力学 Add-in（18 程序，`SOIL.g1a`，英文原生界面） |
| `addin-soil-zh/` | 土力学中文版 Add-in（`SOILZH.g1a`） |
| `addin-civmat/` | 土木工程材料 Add-in（16 程序，`CIVMAT.g1a`，英文） |
| `addin-civmat-chinese/` | 土木工程材料 Add-in（16 程序，`CIVMATC.g1a`，**中英双语 F1 切换**，完整分步计算书） |
| `addin-financing/` | 工程经济学 Add-in（16 程序，`FINANCE.g1a`） |
| `addin-demo/` | gint Add-in 最小示例（`addin-demo.g1a`） |
| `soil/` | 土力学 Casio BASIC 版（15 程序，源码 `.txt` + `.g1m`） |
| `CIVMAT/` | 土木工程材料 Casio BASIC 版（16 程序） |
| `Project_financing/` | 工程经济学 Casio BASIC 版（16 程序） |
| `SANDMxZONE/`、`MIXDESIG/` | 砂细度模数/级配、混凝土配合比基础程序（含 e-Activity） |
| `CIVMAT-Chinese/` | PC 端中文计算书生成器（Python，输出 MD/HTML，供教学参考） |
| `khicas/` | 第三方 KhiCAS 参考文件（非本项目代码） |
| `casio_compile.py` | 纯 Python 编译器/打包器：BASIC→`.g1m`、二进制→`.g1a`、文本→e-Activity |
| `CASIO_BASIC_STANDARD.md` | Casio fx-9860GII BASIC 语法硬约束手册 |
| `docs/` | 开发指南、安装指南、用户教程、技术要点 |

## 快速开始

### 1. 安装 Add-in 到计算器

把 `*.g1a` 拷到 SD 卡根目录 → 插卡 → 计算器 `MENU` → `MEMORY` → `F3`(SD 卡) → 选中文件 →
复制到 **`F2` 存储内存**（**不是**主内存 F1）→ 回主菜单出现图标。若报 `fragmentation error`，
在 `MEMORY` 页面按 `F5` 执行 `Optimize` 后重试。
详见 [`docs/addin-install-guide.md`](docs/addin-install-guide.md)。

### 2. 编译 Casio BASIC 程序（`.g1m`）

需要 Python 3（仅标准库）：

```bash
python casio_compile.py soil/SOILPROP.txt soil/SOILPROP.g1m SOILPROP
python casio_compile.py --selftest
```

### 3. 编译 Add-in（`.g1a`）

Add-in 需在 **Linux / WSL2 Ubuntu** 下用 **fxSDK**（gint）交叉编译，Windows 原生不可行：

```bash
cd addin-civmat-chinese
/home/<user>/.local/bin/fxsdk build-fx     # 产出 CIVMATC.g1a
```

环境搭建与开发要点见 [`docs/addin-development-guide.md`](docs/addin-development-guide.md)。

## 主要程序集

| 程序集 | 形态 | 规模 | 产物 |
|---|---|---|---|
| 土力学 | Add-in | 18 程序（内容含相对密度、承载力修正、分层土压力等） | `addin-soil/SOIL.g1a` |
| 土木工程材料 | Add-in（双语） | 16 程序（砂细度、配合比、水泥/混凝土/钢筋/砖石/沥青等） | `addin-civmat-chinese/CIVMATC.g1a` |
| 工程经济学 | Add-in | 16 程序（资金时间价值、NPV/IRR、方案比选等） | `addin-financing/FINANCE.g1a` |
| 土力学 / 材料 / 经济学 | Casio BASIC | 15 / 16 / 16 程序 | 各目录 `.g1m` |

每个程序的输出都是一份**可誊抄的计算书**：`Given`（已知条件）→ `StepNN`（公式 → 代入本次数值 →
结果）→ `Result`（结论/判定）。`CIVMATC` 还支持中文/英文双语界面与计算书，在菜单内按 `F1` 切换。

## 文档

| 文档 | 说明 |
|---|---|
| [`docs/addin-install-guide.md`](docs/addin-install-guide.md) | Add-in 安装到真机（存储内存/优化/常见报错） |
| [`docs/addin-development-guide.md`](docs/addin-development-guide.md) | gint Add-in 开发指南（工程结构、字体、RAM、`%f` 等坑） |
| [`docs/civmat-addin-user-guide.md`](docs/civmat-addin-user-guide.md) | 土木工程材料 Add-in 使用教程 |
| [`docs/soil-addin-user-guide.md`](docs/soil-addin-user-guide.md) | 土力学 Add-in 使用教程 |
| [`docs/soil-addin-technical-notes.md`](docs/soil-addin-technical-notes.md) | 土力学 Add-in 技术要点 |
| [`docs/finance-addin-user-guide.md`](docs/finance-addin-user-guide.md) | 工程经济学 Add-in 使用教程 |
| [`CASIO_BASIC_STANDARD.md`](CASIO_BASIC_STANDARD.md) | Casio BASIC 语法约束（变量、IfEnd、无 ElseIf 等） |

## 说明

- **Add-in 必须装入存储内存（F2）**；装入主内存会报 `Invalid Type`。
- `khicas/` 仅为第三方资料留存，不属于本项目代码；`CIVMAT-Chinese/` 为 PC 端 Python 生成器，
  不在计算器上运行。
- 本仓库不包含任何商业软件或授权文件。
