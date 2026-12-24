# Casio fx-9860GII BASIC 代码编写标准手册

> 依据 Casio fx-9860GII 官方软件手册（Software User's Guide, Chapter 8 Programming）
> 整理。**本编译器 `casio_compile.py` 已把这些硬约束写死**：违反会在编译时直接报错，
> 不再生成真机无法运行的程序。

---

## 1. 变量命名（最重要，Syntax Error 的头号来源）

官方手册原文：**变量由单字母名字标识（Variables are identified by single-letter names）**。

| 规则 | 说明 |
| --- | --- |
| ✅ 只能是单个大写字母 `A`–`Z` | `A` `B` `N` `Q` … |
| ❌ 多字母 / 多字符名 | `M4` `M236` `a4` `A4` `Mx` `Diff` `Mavg` 全部非法，真机报 **Syntax Error** |
| ❌ 小写字母 | 变量只用 `A`–`Z`（大写）；真机 ALPHA 键出来的就是大写 |
| ⚠️ `r`、`θ` | 官方手册虽把它们列为可用的「名字」，但它们是保留字符/极坐标变量，**不能当变量名用** |

**变量不够用怎么办？**
- 复用 `A`–`Z` 26 个字母；或用数据容器：
  - `List 1`–`List 26` —— 列表（数组）
  - `Mat A`–`Mat Z` —— 矩阵
  - `Str 1`–`Str 20` —— 字符串
- 乘法必须显式写 `×`：`M4` 不会当成 `M × 4`，而是非法变量名。

---

## 2. 标签（Lbl / Goto）

```
Goto <标签名>  ~  Lbl <标签名>
```

**标签名只能是：数字 `0`–`9` 或单字母 `A`–`Z`（含 `r`、`θ`）。**

| 错误 | 正确 |
| --- | --- |
| `Lbl START` / `Goto START` | `Lbl 0` / `Goto 0` |
| `Lbl PAR` / `Goto PAR` | `Lbl 1` / `Goto 1` |
| `Lbl END` / `Goto END` | `Lbl 2` / `Goto 2` |

> 多字母标签名（START、END、PAR…）同样是 Syntax Error 来源，编译器已一并拦截。

---

## 3. 控制流

### 3.1 条件 If

```
If <条件> Then
   …
Else
   …
IfEnd
```

- 关键字是 **`IfEnd`**（**不是** `EndIf`）。
- **没有 `ElseIf`**。多分支用嵌套：

```
If 条件1 Then
   …
Else If 条件2 Then
   …
Else If 条件3 Then
   …
Else
   …
IfEnd
IfEnd
IfEnd
```

> 每个 `If` 必须配一个 `IfEnd`，数量要平衡。

> ⚠️ **Then / Else 是「行首」关键字**：真机上 `Then`、`Else` 位于一行**开头**（独占一行或接首个语句），从不在条件行末写 `If 条件 Then`。你在源码里可以照常写 C 风格 `If 条件 Then`，**编译器会自动把行尾的 `Then` 拆到下一行**，生成真机认可的字节流（否则真机会把 `If 条件 Then` 当单行 If，其后的 `IfEnd` 报 Syntax Error）。

### 3.2 循环 For

```
For 1→A To 10 Step 2
   …
Next
```

- 语法：`For <初值>→<变量> To <终值> Step <步长>` … `Next`。
- `Step` 可省略，默认步长 1。

### 3.3 循环 While / Do

```
While <条件>
   …
WhileEnd
```

```
Do
   …
LpWhile <条件>
```

> ⚠️ `Do`/`LpWhile` 官方手册有，但**本编译器暂未 token 化**，现阶段请用 `For`/`While`。

---

## 4. 输入 / 输出

| 功能 | 写法 | 说明 |
| --- | --- | --- |
| 赋值 | `表达式→变量` | `→` 是赋值箭头 |
| 输入 | `"提示"?→A` | **`?` 必须在引号外面**；`"提示?"→A` 是错的（`?` 变成字符串文本，不触发输入） |
| 显示文字 | `"内容"` | 引号内文字原样显示 |
| 显示并暂停 | `◢` | Display 指令 |

---

## 5. 运算符

| 类型 | 运算符 |
| --- | --- |
| 算术 | `+` `-` `×`（乘） `÷`（除） |
| 比较 | `=` `<` `>` `≥` `≤` `≠` |
| 逻辑 | `And` `Or` `Not` |

> 源码里 `*` 会自动映射成 `×`、`/` 映射成 `÷`（真机显示 × ÷）。
> 幂是 `^`，赋值是 `→`。

---

## 6. 常用函数

| 函数 | 作用 |
| --- | --- |
| `Int(x)` | 取整（截断小数） |
| `Intg(x)` | 不大于 x 的最大整数 |
| `Frac(x)` | 取小数部分 |
| `Abs(x)` | 绝对值 |
| `RndFix(x, n)` | 四舍五入到 n 位小数 |

---

## 7. 编译器强制检查（已写死）

`casio_compile.py` 在编码程序前会扫描源码（自动跳过**字符串**和**注释**），
凡出现「**含字母、长度 > 1、且不是已支持关键字/函数**」的标识符，直接**编译失败**并列出
行号和违规标识符。

**编译器当前已支持（可直接使用）：**

```
If Then Else IfEnd   For To Step Next   While WhileEnd   Lbl Goto
Int(  Intg(  Frac(  Abs(  RndFix(
And  Or  Not
→  ◢  ?   + - × ÷  = < > ≥ ≤ ≠
```

**官方手册有、但编译器暂未支持（会被当作非法标识符拦截，或需后续扩展）：**

```
Do LpWhile   Dsz Isz   Menu   Locate   Getkey   Dim
List Mat Str   Prog（子程序）   其他统计/绘图命令
```

> 使用上面这些命令前，需先在 `casio_compile.py` 的 `BASIC_TOKEN_MAP` 里补上对应 token，
> 否则程序会编译失败或真机报错。

---

## 8. 常见错误对照表

| 错误写法 | 正确写法 | 原因 |
| --- | --- | --- |
| `M4` `a4` `A4` `M236` `Mx` | 单字母 `A`–`Z` | 变量只能单字母 |
| `EndIf` | `IfEnd` | 关键字拼写 |
| `ElseIf …` | `Else If …`（嵌套）+ 补 `IfEnd` | 无 ElseIf |
| `"提示?"→A` | `"提示"?→A` | `?` 须在引号外 |
| `Lbl START` / `Goto END` | `Lbl 0` / `Goto 2` | 标签只能 0–9 或 A–Z |
| `M42`（想表示 M4×2） | `M*2`（或 `A*2`，用单字母变量） | 乘法显式 `×` |
