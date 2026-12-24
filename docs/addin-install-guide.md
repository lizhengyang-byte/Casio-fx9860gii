# fx-9860GII Add-in（.g1a）安装指南

本文档整理 Casio fx-9860G 系列计算器安装 Add-in（`.g1a`）应用的官方指南链接与真机实测步骤。

## 官方指南（三个来源）

1. **Casio 官方 Add-in 安装指南（英文 PDF）**
   <https://support.casio.com/pdf/004/9860G_Addin_install_E.pdf>

2. **Casio fx-9860G 系列 Add-in 安装指南（简体中文，Internet Archive）**
   <https://archive.org/details/9860-g-addin-install-cn/9860G_Addin_Install_CN>

3. **Casio 官方 Install.pdf（edu.casio.com）**
   <https://edu.casio.com/products/dl_data/Install.pdf>

---

## 实测结论（2026-12-20，fx-9860GII SD 真机）

### ⚠️ 关键：Add-in 必须装进「存储内存」，不是「主内存」

- `.g1a` 装进 **主内存（Main Memory）** 会报 **"Invalid Type"**。
- 正确目标是 **存储内存（Storage Memory）**。
- `.g1a` 不能像 `.g1m` 程序那样用 USB 存储模式直接拖进去（USB 存储模式只暴露主内存/数据区，不碰 Add-in 区）。

### 方法一：SD 卡（本机实测通过 ✅）

1. 用读卡器把 `.g1a` 拷到 SD 卡**根目录**（别放子文件夹）。
2. SD 卡插入计算器。
3. `MENU` → `MEMORY`（内存管理）。
4. 内存管理界面三个页签：`F1` 主内存 / `F2` 存储内存 / `F3` SD 卡。
5. 按 `F3` 进 SD 卡，光标选中 `.g1a` 文件。
6. 选「复制」，目标选 **`F2` 存储内存**，`EXE` 确认。
7. 回到主 `MENU`，Add-in 图标出现，进去运行。

### 方法二：FA-124 软件（USB）

1. 电脑装官方 **FA-124**（fx-9860G 系列传输软件）。
2. 计算器 USB 连电脑，计算器选 **通信 / Communication 模式**（不是存储模式）。
3. FA-124 里把 `.g1a` 拖到计算器存储区（Storage）。

---

### ⚠️ fragmentation error（碎片化）—— 真机实测已解决 ✅

复制 `.g1a` 时如果报 **"fragmentation error please optimize"**：

- **不是文件坏、不是文件太大**。有开发者把 1.43MB 的 KhiCAS `.g1a` 装进 fx-9860GII 都能用，几十~几百 KB 的 add-in 完全没问题。
- 含义：存储内存的**空闲空间被切成了不连续的小块**，放不下需要连续空间的文件。
- **关键陷阱**：`MEMORY` 里显示的"剩余空间"统计的是**空闲总量**，不是**最大连续块**。所以即便显示还有 1.5MB 空闲，也可能报 fragmentation error。
- **解决**：`MENU` → `MEMORY` → `F5`（OPT/Optimize，有的机型标 OPTN）→ 显示 "Complete!" → 重新复制。
- **注意**：优化后"剩余空间"数字可能**完全不变**——这是正常的（优化是整理碎片，不是释放空间）。
- 参考：[Fragmentation ERROR 说明](http://www.manua.ls/casio/fx-9860gii-sd/manual?p=304)、[Optimizing the Storage Memory](https://manualslib.com/manual/463299/Casio-Fx-9860g-Series.html?page=593)。

如果优化两三次仍报错，再按顺序排：①确认目标确是 F2 存储内存；②删掉不用的 e-Activity/图片/旧 add-in 再优化；③换 SD 卡或 FA-124 路线重传。

---

## 排查表

| 现象 | 原因 | 解决 |
|------|------|------|
| 复制时报 "Invalid Type" | 目标选成了主内存 | 目标改成存储内存（F2） |
| "Memory Full" / 储存空间不足 | 存储内存满 | 删多余文件，或跑 MEMORY 菜单里的「优化」 |
| 复制时报 "fragmentation error please optimize" | 存储内存碎片化（空闲空间不连续） | `MEMORY` → `F5` 优化 → 重新复制；优化后剩余空间数字不变属正常 |
| Add-in 图标没出现 | 装进了主内存 / 装在 SD 卡子文件夹 | 装到存储内存、文件放 SD 卡根目录 |
