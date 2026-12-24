# KhiCAS for Casio fx-9860GII

本文件夹是 KhiCAS（χCAS，基于 Giac/Xcas 移植的计算机代数系统）在 Casio 计算器上的相关文件。

## 重要结论（型号匹配）

- **官方 KhiCAS 不支持 fx-9860GII**。官方只支持：CG10 / CG20 / CG50（彩色）与 **fx-9750GIII / fx-9860GIII**（黑白）。
- fx-9860GII（不是 GIII）只能使用社区精简版（本文件夹里的 `SH3`/`SH4` 两个 `.G1A`），且该精简版是社区用 AI 工具"Vibe Coding"生成、**非官方、实验性**。
- 如果你的机器其实是 **fx-9860GIII**（2020 年后、机身/包装写 GIII），请直接使用官方的 `khicasen-official-FX9860GIII.g1a`，不要用 SH3/SH4 精简版。

## 文件清单

| 文件 | 适用型号 | 说明 |
| --- | --- | --- |
| `KHICAS-fx9860GII-SH3.G1A` | fx-9860GII（SH3 CPU） | 社区精简版，作者实测可用 |
| `KHICAS-fx9860GII-SH4.G1A` | fx-9860GII（SH4 CPU） | 社区精简版，**社区反馈无法运行（已知问题，作者已弃坑）** |
| `khicas-fx9860gii-lite.7z` | 源码/打包 | 精简版打包（含源码，10.3 MB） |
| `khicasen-official-FX9860GIII.g1a` | **fx-9860GIII / fx-9750GIII** | 官方 KhiCAS（约 2 MB，超出 GII 的 1472 KiB 上限，GII 装不下） |
| `manual-khicas-official.html` | 参考 | 官方 KhiCAS 使用手册（英文，保存自官网） |
| `source-thread-cncalc-25919.html` | 参考 | 精简版出处帖（cnCalc 论坛 25919 号帖存档） |

## SH3 / SH4 如何区分（fx-9860GII）

fx-9860GII 有两种 CPU 版本：
- **SH3**：较早期机型。
- **SH4**：较新机型，机身通常标注 **"USB POWER GRAPHIC 2"**。

判断方法（任一即可）：
1. 看机身/包装是否写 "USB POWER GRAPHIC 2" —— 有则是 SH4。
2. 进入系统自检模式（`MENU` 里 `SYSTEM` → `VERSION`），查看版本信息里的硬件标识。
3. 用连机软件（FA-124 / 官方 Transfer）查看设备信息。

## 安装方法

1. 用 Casio 官方传输软件（FA-124 / FA-SH4，或随附的 Transfer 软件）连接计算器。
2. 把对应 `.G1A` 文件传到计算器的存储（Storage Memory）。
3. 在计算器主菜单（MENU）里找到 KhiCAS 图标运行。

> 注意：fx-9860GII 的 ADD-IN 大小上限为 **1472 KiB**。精简版装完机内存储仅剩约 2 KiB，属正常。

## 来源

- 官方 KhiCAS（χCAS）：<https://www-fourier.univ-grenoble-alpes.fr/~parisse/casio/khicasioen.html>
- 官方 fx-9860GIII 文件：<https://www-fourier.univ-grenoble-alpes.fr/~parisse/casio/khicasen.g1a>
- 社区精简版（GII 系列）：<https://www.cncalc.org/forum.php?mod=viewthread&tid=25919>
