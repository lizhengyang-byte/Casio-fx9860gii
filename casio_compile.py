r"""
casio_compile.py
Casio fx-9860GII 程序编译 / 打包工具。支持：

  1. BASIC 文本源码  ->  g1r / g2r / g1m / g2m / g3m   （自己写的计算脚本）
  2. 已编译 SH 二进制 ->  g1a                            （高性能独立菜单工具 Add-in）
  3. UTF-8 文本/公式 ->  g2e / g1e                      （e-Activity 活动文档）

用法示例：
  # BASIC 脚本 -> 主存 / 存储内存程序（容器头已按公开逆向文档实现）
  python casio_compile.py myprog.txt myprog.g1m MYPROG
  python casio_compile.py myprog.txt myprog.g2m MYPROG
  python casio_compile.py myprog.txt myprog.g1r MYPROG

  # 已用 fxSDK 编译出的原始二进制（objcopy -O binary）-> g1a
  python casio_compile.py addin.bin addin.g1a MENU --icon icon.pbm --version 01.00.0000

  # e-Activity 文档（每行 = 一条 eActivity 行，支持 \frac \sqrt ^ _ 等标记）
  python casio_compile.py notes.txt PHYS.g2e PHYS

  # 查看 / 校验文件头
  python casio_compile.py --dump myprog.g1m

参考来源（逆向文档）：
  - Planète-Casio Bible:  g1m_general_format.txt
  - Cemetech 论坛:        "G1M, G2M, G3M file types"
  - Casiopeia 论坛:       "Casio 9860 G1M file format" (SimonLothar)
  - fxSDK 源码:           fxgxa/g1a.h, fxgxa/g3a.h
  - Cemetech WikiPrizm:   G3A_File_Format

[!] 已知限制（务必阅读）：
  1. BASIC token 码表已换成 Casio fx-9860G 真实 FONTCHARACTER 编码（来源 Cahute
     项目 chars.toml，并用真实 G1M 文件逐字节核对）：算术运算符 +-*÷、指令
     If/Then/Else/IfEnd/For/To/Step/Next/While/WhileEnd、Lbl/Goto、逻辑
     And/Or/Not、函数 Int/Intg/Frac 均已覆盖。⚠️ Abs( 与 RndFix( 的 token
     未经真机验证、已从码表移除（会按非法标识符拦截）：需要四舍五入请用
     Int(100*X+0.5)/100，需要绝对值/差值请用 Or 判断（如 Q>0.2 Or Q<-0.2）。
     未收录的指令（矩阵/绘图等）会退化为 ASCII 文本，真机上可能出错。
  2. 程序正文结构 = 8 字节密码 + 2 字节保留 + token 正文（行尾 0x0D，末行 0x00），
     正文按 4 字节对齐补 0x00（正文长度 ≡ 2 mod 4，即整体数据块为 4 的倍数），
     与真实 G1M 文件（含空程序样本）一致。
  3. g1m/g1r/g2m/g2r 类型字节统一为 0x31（MCS 内存文件，SimonLothar 文档 + 真实
     样本证实）；g3m=0x75。g2m 与 g1m 的区别仅在于是否含 SETUP/Alpha 存储组，
     对单个 BASIC 程序两者字节相同。
  4. g1a 只做「打包」（头 + 图标 + 已编译的 SH3/SH4 机器码），不含 C→SH 交叉编译；
     交叉编译请使用 fxSDK（gcc-sh3/sh4）。g1a 不可由 BASIC 文本直接生成。
  5. g2e/g1e 是 e-Activity「文本/公式文档」，不是 BASIC 程序：输入为 UTF-8 文本，
     每行一条，行内空格【保留】（与 BASIC 路径相反）；支持 \frac \sqrt ^ _ \note
     等标记与常用数学符号（希腊字母、∇ ∂ ∞ ≤ ≥ ≠ × ÷ ° ¹²³ 等）。容器与公式编码
     按 EactMaker 官方输出逆向（来源 navarroaxel/casio-eactgen-py，码表 Cahute
     chars.toml），但字符集只收录常用子集，未收录的 Unicode 会报错。
  6. 仅供学习研究，不能替代 BIDE / FA-124 / 官方工具。
"""

import sys
import os
import struct
import datetime


# ======================================================================
# 公共标准头（0x20 = 32 字节）
# ======================================================================
# 所有 Casio 计算器读写的文件共用同一套标准头：写入前对前 0x20 字节整体按位取反。
# 非取反形式（内存形态）里，0x00 处是 "USBPower"，取反后变成 AA AC BD AF ... 8D。
#
# 文件类型标识（非取反值，已用真实 G1M 文件核对）：
#   g1m / g1r / g2m / g2r = 0x31   （fx-9860G 系 MCS 内存文件，SimonLothar 文档 + 真实样本）
#   g3m = 0x75                     （fx-CG/Prizm）
#   g1a = 0xF3                     （fx-9860G add-in）
#   g1e / g2e = 0x49               （e-Activity 活动文档，见下方 eActivity 章节）
MCS_TYPE = {
    "g1m": 0x31, "g1r": 0x31,
    "g2m": 0x31, "g2r": 0x31,
    "g3m": 0x75,
    "g1a": 0xF3,
}

_MCS_FORMATS = ("g1m", "g1r", "g2m", "g2r", "g3m")


def build_standard_header(fmt, total_size, data_size=0, code_checksum=0x0000):
    """构造 0x20 字节标准头（返回「已取反」的写入形态）。

    fmt          : 见 MCS_TYPE 键。
    total_size   : 整个文件字节数。
    data_size    : 子块数据长度（g3m 的 0x1C/0x1D 会用到）。
    code_checksum: 0x16-0x17 处校验值（仅 g1a 使用；MCS 文件为占位）。
    """
    h = bytearray(32)
    h[0:8] = b"USBPower"
    h[8] = MCS_TYPE[fmt]
    h[9:14] = b"\x00\x10\x00\x10\x00"            # 固定序列
    h[14] = ((total_size & 0xFF) + 0x41) & 0xFF  # control1
    h[15] = 0x01                                  # 固定序列
    h[16:20] = struct.pack(">I", total_size)      # 文件大小（大端）
    h[20] = ((total_size & 0xFF) + 0xB8) & 0xFF  # control2

    if fmt == "g1a":
        h[21] = 0x00
        h[22:24] = struct.pack(">H", code_checksum & 0xFFFF)
        h[24:30] = b"\x00" * 6
    elif fmt == "g3m":
        h[21] = 0xFE
        h[22:24] = b"\xFF\xFF"
        h[24:28] = b"\xFF" * 4
        inv_lsb = (~total_size) & 0xFF
        h[28] = 0xFF ^ ((inv_lsb - 0x5E) & 0xFF)                # 0x1C
        h[29] = 0xFF ^ ((0x38 - (data_size & 0xFF)) & 0xFF)     # 0x1D
    else:  # g1m / g1r / g2m / g2r
        h[21] = 0xFF
        h[22:24] = b"\xFF\xFF"
        h[24:30] = b"\xFF" * 6

    # 0x1E-0x1F：对象数量。MCS 文件为 1；add-in 不用，置 0。
    h[30:32] = b"\x00\x01" if fmt != "g1a" else b"\x00\x00"

    return bytes(b ^ 0xFF for b in h)


# ======================================================================
# BASIC 源码 -> 程序正文
# ======================================================================
# Casio fx-9860G 字符集（FONTCHARACTER，变长 1~2 字节编码）真实码表。
# 来源：Cahute 项目 chars/chars.toml（权威码表），并已用真实 G1M 文件
# （10PRINT.G1M / SHOWKEY.G1M 等）逐字节核对。
#
# ⚠️ 真机能否运行，关键就三点，缺一不可：
#   1. 算术运算符【不是 ASCII】： + =0x89   - =0x99   × =0xA9   ÷ =0xB9
#      （若写成 ASCII 0x2B/0x2D/0x2A/0x2F，计算器会当成字符串字面量）
#   2. 指令是 0xF7xx 双字节 opcode；逻辑 And/Or/Not 是 0x7Fxx 双字节。
#   3. 赋值箭头 → =0x0E，输出 ◢ =0x0C，换行 =0x0D，输入 ? =0x3F。
#
# 比较运算符 < = > 以及字母、数字、. , : " ( ) ? 等确实是 ASCII，可直接透传。
# 注意：空格在字符串外会被丢弃（见 tokenize_line），不能透传。
BASIC_TOKEN_MAP = {
    # 控制流指令（0xF7xx 双字节 opcode）
    "WhileEnd": b"\xF7\x09",
    "While":    b"\xF7\x08",
    "IfEnd":    b"\xF7\x03",
    "Then":     b"\xF7\x01",
    "Else":     b"\xF7\x02",
    "For":      b"\xF7\x04",
    "To":       b"\xF7\x05",
    "Step":     b"\xF7\x06",
    "Next":     b"\xF7\x07",
    "If":       b"\xF7\x00",
    # 跳转 / 数值函数（单字节）
    "Lbl":      b"\xE2",
    "Goto":     b"\xEC",
    "Int(":     b"\xA6\x28",   # Int 取整（截断）+ 左括号
    "Intg(":    b"\xDE\x28",   # Intg 最大整数
    "Frac(":    b"\xB6\x28",   # Frac 小数部分
    # ⚠️ 数学函数 sin/cos/tan/ln/log/arctan/e^ 已移除：token 未经真机验证，真机会报
    # Syntax Error（2026-12 真机实测确认）。需要三角函数/对数时由使用者在机上算好值再输入。
    # ⚠️ Abs( / RndFix( 也已移除：同上原因。
    # 需要四舍五入用 Int(100*X+0.5)/100；需要差值判断用 Q>0.2 Or Q<-0.2。
    # 逻辑运算（0x7Fxx 双字节）
    "And":      b"\x7F\xB0",
    "Or":       b"\x7F\xB1",
    "Not":      b"\x7F\xB3",
}

# 特殊单字符（优先于 ASCII 透传）
BASIC_CHAR_MAP = {
    "→": b"\x0E",   # 赋值箭头（store）
    "◢": b"\x0C",   # 输出并暂停（Disp）
    "≠": b"\x11",
    "≤": b"\x10",
    "≥": b"\x12",
    "⇒": b"\x13",
    # 算术运算符（非 ASCII！）
    "+": b"\x89",
    "-": b"\x99",
    "*": b"\xA9",   # 乘法 ×
    "/": b"\xB9",   # 除法 ÷
    "×": b"\xA9",
    "÷": b"\xB9",
}

# 关键字按长度降序排好，供最长匹配使用
_SORTED_TOKENS = sorted(BASIC_TOKEN_MAP, key=len, reverse=True)

# 纯字母关键字（函数名去掉左括号）。这些多字母标识符是合法命令/函数，不是变量。
_LETTER_KEYWORDS = {kw.rstrip("(") for kw in BASIC_TOKEN_MAP}


def check_variable_names(source_text: str):
    """扫描 BASIC 源码，找出非法的多字母标识符（返回 [(行号, 标识符), ...]）。

    Casio fx-9860G BASIC 硬约束（官方手册）：
      - 变量只能是单字母 A-Z（r/θ 不能作变量名）
      - Goto/Lbl 标签只能是数字 0-9 或单字母 A-Z
    因此 M4、M236、a4、A4、Mx 这类多字母名真机必报 Syntax Error。
    本函数跳过字符串（引号内）与注释（' 之后），收集「以字母开头、长度>1、
    且不是已支持关键字/函数」的标识符。隐式乘法（如 1.15A=1.15×A、100I=100×I）
    以数字开头，属于合法写法，不拦。
    """
    problems = []
    text = source_text.replace("\r\n", "\n").replace("\r", "\n")
    for lineno, line in enumerate(text.split("\n"), 1):
        in_string = False
        i, n = 0, len(line)
        while i < n:
            ch = line[i]
            if ch == '"':
                in_string = not in_string
                i += 1
                continue
            if not in_string and ch == "'":
                break  # 注释到行尾，全部跳过
            if not in_string and ch.isalnum():
                j = i
                while j < n and line[j].isalnum():
                    j += 1
                word = line[i:j]
                # 只把「以字母开头的多字符串」判为非法标识符（M4、Mx、a4 等）。
                # 以数字开头的串是隐式乘法（1.15A=1.15×A、100I=100×I），合法，不拦。
                if (len(word) > 1 and word[0].isalpha()
                        and word not in _LETTER_KEYWORDS):
                    problems.append((lineno, word))
                i = j
            else:
                i += 1
    return problems


def tokenize_line(line: str) -> bytes:
    """把一行 BASIC 源码按「关键字最长匹配 → 特殊字符 → ASCII 透传」转成 token 字节。

    Casio 真机程序里，指令与参数之间【没有空格】——空格只在字符串字面量（引号内）
    和注释（' 之后）里才是有意义的内容（真实 G1M 文件如 CONNECT4.G1M 已证实：
    源码 "3→Dim List 9" 存成 "3→DimList9"，而字符串 "--- ROUND ---" 里的空格
    全部保留）。因此本函数：
      - 字符串外、注释外：丢弃空格
      - 字符串内、注释内：保留空格
    算术 +-*/ 即使出现在字符串里，也仍映射为真实运算符码（同 CONNECT4 的 0x99）。
    """
    out = bytearray()
    idx = 0
    n = len(line)
    in_string = False
    while idx < n:
        ch = line[idx]

        # 引号切换字符串状态
        if ch == '"':
            out.append(0x22)
            in_string = not in_string
            idx += 1
            continue

        # 注释：' 到行尾原样保留（含空格）
        if not in_string and ch == "'":
            for c in line[idx:]:
                if c in BASIC_CHAR_MAP:
                    out.extend(BASIC_CHAR_MAP[c])
                elif 0x20 <= ord(c) <= 0x7E:
                    out.append(ord(c))
            break

        # 字符串外：丢弃空格（Casio 指令/参数之间不存空格）
        if not in_string and ch == " ":
            idx += 1
            continue

        if not in_string:
            # 1) 关键字（最长优先，避免 If/IfEnd、Int/Intg 之类互相抢）
            for kw in _SORTED_TOKENS:
                if line.startswith(kw, idx):
                    out.extend(BASIC_TOKEN_MAP[kw])
                    idx += len(kw)
                    break
            else:
                # 2) 特殊单字符
                if ch in BASIC_CHAR_MAP:
                    out.extend(BASIC_CHAR_MAP[ch])
                # 3) ASCII 透传（0x20-0x7E）
                elif 0x20 <= ord(ch) <= 0x7E:
                    out.append(ord(ch))
                idx += 1
        else:
            # 字符串内：特殊字符照常映射，其余 ASCII 透传（含空格）
            if ch in BASIC_CHAR_MAP:
                out.extend(BASIC_CHAR_MAP[ch])
            elif 0x20 <= ord(ch) <= 0x7E:
                out.append(ord(ch))
            idx += 1
    return bytes(out)


def _split_else_if(lines):
    """把「Else If ...」拆成「Else」+「If ...」两行。

    Casio 真机里 Else 是行首关键字、必须独占一行；若其后接 If 分支，If 要另起一行
    （真实 G1M 文件从无 ``Else If ...`` 同行的写法）。这里在 token 化前把 C 风格的
    ``Else If 条件 Then`` 拆成 Else / If 条件 / Then 三行——其中行尾的 Then 仍由
    _split_trailing_then 拆。字符串内、注释内的 Else / If 不动。
    """
    out = []
    for line in lines:
        in_string = False
        split_at = -1
        i, n = 0, len(line)
        while i < n:
            ch = line[i]
            if ch == '"':
                in_string = not in_string
                i += 1
                continue
            if not in_string and ch == "'":
                break  # 注释到行尾，Else/If 不算关键字
            if not in_string and line.startswith("Else", i):
                j = i + 4
                if (i == 0 or not line[i - 1].isalnum()) and (j == n or not line[j].isalnum()):
                    # Else 后紧跟的 If 才是要拆的分支关键字
                    k = j
                    while k < n and line[k] == " ":
                        k += 1
                    if line.startswith("If", k):
                        k2 = k + 2
                        if k2 == n or not line[k2].isalnum():
                            split_at = k  # 在 If 之前切分
                            break
            i += 1
        if split_at >= 0:
            head = line[:split_at].rstrip()
            if head:
                out.append(head)
            out.append(line[split_at:])
        else:
            out.append(line)
    return out


def _split_trailing_then(lines):
    """把「行尾的 Then」拆成独立一行（Casio 真机要求 Then/Else 位于行首）。

    真实 G1M 文件里从未出现 ``If <条件> Then`` 这种 Then 跟在条件行末的写法
    （9 个真实样本共 0 处），一律是 ``If <条件>`` 换行 ``Then``（Then 独占一行，
    或接首个语句；见 SUDOKU/CONNECT4/SHOWKEY）。若源码用 C 风格 ``If ... Then``，
    真机会把 ``If <条件> Then`` 当单行 If（Then 后无语句），其后的 IfEnd 就变成
    无匹配的 Syntax Error。因此这里在 token 化前把行尾 Then 拆到下一行；
    字符串内 / 注释内的 Then 不动。
    """
    out = []
    for line in lines:
        in_string = False
        i, n = 0, len(line)
        last_then = -1
        while i < n:
            ch = line[i]
            if ch == '"':
                in_string = not in_string
                i += 1
                continue
            if not in_string and ch == "'":
                break  # 注释到行尾，Then 不算关键字
            if not in_string and line.startswith("Then", i):
                j = i + 4
                if (i == 0 or not line[i - 1].isalnum()) and (j == n or not line[j].isalnum()):
                    last_then = i
            i += 1
        # 仅当 Then 是行末最后一个非空白 token 时才拆（单行 If ... Then 语句不拆）
        if last_then >= 0 and line[last_then:].rstrip() == "Then":
            head = line[:last_then].rstrip()
            if head:
                out.append(head)
            out.append("Then")
        else:
            out.append(line)
    return out


def encode_program(source_text: str, password: str = "") -> bytes:
    """把整个 BASIC 源码编码为 g1m 程序正文（含密码头）。

    布局（已对照真实 G1M 文件）：
      0x00  8 字节  密码（明文，不足补 0x00；无密码时为 8 个 0x00）
      0x08  2 字节  保留（0x00 0x00）
      0x0A  ...     程序正文：每行 token + 换行 0x0D，最后一行以 0x00 结尾
    """
    problems = check_variable_names(source_text)
    if problems:
        detail = "；".join(f"第{ln}行 {w!r}" for ln, w in problems)
        raise ValueError(
            "检测到非法的多字母标识符（Casio 变量/标签只能是单字母 A-Z 或数字 0-9）："
            + detail
            + "。请改用单字母变量 A-Z（数据多用 List 1-26）。"
        )

    lines = source_text.replace("\r\n", "\n").replace("\r", "\n").split("\n")
    while lines and lines[-1] == "":     # 去掉末尾空行
        lines.pop()
    lines = _split_else_if(lines)        # Else If -> Else + If 各占一行（Casio 真机要求）
    lines = _split_trailing_then(lines)  # 行尾 Then 移到下一行行首

    body = bytearray()
    if lines:
        for i, line in enumerate(lines):
            body.extend(tokenize_line(line))
            body.append(0x0D if i < len(lines) - 1 else 0x00)  # 末行用 0x00 收尾
    else:
        body.append(0x00)                # 空程序：仅一个终止符

    # 4 字节对齐：真实 G1M 文件的正文字节数恒满足 len(body) ≡ 2 (mod 4)，
    # 等价于「8 密码 + 2 保留 + 正文」总长是 4 的倍数（主存按 4 字节对齐）。
    # 空程序样本正文 = 00 00，非空样本在末行 0x00 后还有 1~3 个填充字节（FA-124
    # 留的垃圾，如 "BO"/"RBO"，解码器在 0x00 即停止、无视其值），此处用 0x00 填充。
    while len(body) % 4 != 2:
        body.append(0x00)

    pw = password.encode("ascii", "replace")[:8].ljust(8, b"\x00")
    return pw + b"\x00\x00" + bytes(body)


# ======================================================================
# BASIC 程序 -> g1m / g2m / g3m / g1r / g2r
# ======================================================================
def _fix_name(name: str, width: int) -> bytes:
    """把程序名 / add-in 名压成定宽 ASCII 字节（不足补 0）。"""
    return name.encode("ascii", "replace")[:width].ljust(width, b"\x00")


def build_basic(prog_name: str, program_data: bytes, fmt: str) -> bytes:
    """组装单个 BASIC 程序的容器（标准头 + PROGRAM 分区块 + 子块 + 正文）。

    布局：
      0x00  32  标准头
      0x20  16  分区 ID "PROGRAM"
      0x30   4  子块数量 = 1（大端）
      0x34   8  目录名 "system"
      0x3C   8  程序名
      0x44   1  目录类型 0x01（BASIC 程序）
      0x45   4  正文长度（大端）
      0x49   3  填充
      0x4C ...  程序正文（= 8 字节密码 + 2 字节保留 + token 正文，见 encode_program）
    """
    if fmt not in _MCS_FORMATS:
        raise ValueError(f"不支持的 BASIC 容器格式：{fmt}")

    name8 = _fix_name(prog_name, 8)

    part = b"PROGRAM" + b"\x00" * 9                 # 16 字节
    part += struct.pack(">I", 1)                    # 子块数量（大端）

    subpart = (b"system" + b"\x00\x00")             # 8 字节目录名
    subpart += name8                                 # 8 字节程序名
    subpart += bytes([0x01])                         # 目录类型：BASIC 程序
    subpart += struct.pack(">I", len(program_data))  # 正文长度（大端）
    subpart += b"\x00" * 3                           # 3 字节填充

    body = part + subpart + program_data
    total_size = 0x20 + len(body)
    header = build_standard_header(fmt, total_size, data_size=len(program_data))
    return header + body


# ======================================================================
# Add-in -> g1a
# ======================================================================
G1A_HEADER_SIZE = 0x200


def g1a_code_checksum(code: bytes) -> int:
    """0x16-0x17 处校验：文件偏移 0x300（= code 偏移 0x100）起 8 个 16 位大端字的和。"""
    if len(code) < 0x110:
        raise ValueError(
            "机器码太短：g1a 需要在 code 偏移 0x100（文件偏移 0x300）处存在 "
            "16 字节的校验区，请使用 fxSDK 链接出的完整二进制。"
        )
    shorts = struct.unpack(">8H", code[0x100:0x110])
    return sum(shorts) & 0xFFFF


def icon_from_pbm(raw: bytes) -> bytes:
    """把 30x17 的 P1(ASCII) PBM 图标转成 g1a 的 68 字节单色位图（每行 4 字节，MSB 优先）。"""
    lines = []
    for line in raw.decode("ascii", "replace").splitlines():
        line = line.split("#", 1)[0].strip()
        if line:
            lines.append(line)
    tokens = " ".join(lines).split()
    if not tokens or tokens[0] != "P1":
        raise ValueError("图标需为 P1(ASCII) PBM 文本（30x17）")
    w, h = int(tokens[1]), int(tokens[2])
    if (w, h) != (30, 17):
        raise ValueError(f"图标需为 30x17，收到 {w}x{h}")
    bits = [t == "1" for t in tokens[3:] if t in ("0", "1")]
    if len(bits) < w * h:
        raise ValueError("PBM 位数不足")
    bits = bits[: w * h]

    out = bytearray(68)
    for row in range(h):
        for col in range(w):
            if bits[row * w + col]:
                out[row * 4 + col // 8] |= 0x80 >> (col % 8)
    return bytes(out)


def load_icon(path):
    """读取图标：P1 PBM 文本自动转换，68 字节原始数据直接使用，缺省返回空白图标。"""
    if not path:
        return bytes(68)
    raw = open(path, "rb").read()
    if raw.lstrip().startswith(b"P1"):
        return icon_from_pbm(raw)
    if len(raw) == 68:
        return raw
    raise ValueError(f"无法识别的图标文件（需 30x17 PBM 或 68 字节原始位图）：{path}")


def build_g1a(name, code, icon=None, internal=None, version="01.00.0000", date=None):
    """把已编译的 SH 二进制打包成 g1a（0x200 头 + 机器码）。

    头布局（非取反前）：
      0x000  标准头 0x20 字节（magic "USBPower"、类型 0xF3、大小、0x16 校验）
      0x020  内部名（"@NAME" 形式，<=8 字符含 @）
      0x030  版本 "MM.mm.pppp"
      0x03C  构建日期 "yyyy.MMdd.hhmm"
      0x04C  图标（30x17 单色，68 字节）
      0x1D4  add-in 显示名
      0x1F0  文件大小（大端，第二副本）
      0x200  机器码
    """
    if isinstance(icon, (bytes, bytearray)):
        icon = bytes(icon)[:68].ljust(68, b"\x00")
    else:
        icon = load_icon(icon)
    internal = internal or ("@" + name).upper()
    if date is None:
        now = datetime.datetime.now()
        date = f"{now.year:04d}.{now.month:02d}{now.day:02d}.{now.hour:02d}{now.minute:02d}"

    total_size = G1A_HEADER_SIZE + len(code)
    csum = g1a_code_checksum(code)

    header = bytearray(build_standard_header("g1a", total_size, code_checksum=csum))
    header += bytearray(G1A_HEADER_SIZE - 0x20)      # 标准头之外的剩余头部区，先清零

    header[0x20:0x28] = _fix_name(internal, 8)
    header[0x30:0x3A] = version.encode("ascii", "replace")[:10].ljust(10, b"\x00")
    header[0x3C:0x4A] = date.encode("ascii", "replace")[:14].ljust(14, b"\x00")
    header[0x4C:0x90] = icon
    header[0x1D4:0x1DC] = _fix_name(name, 8)
    header[0x1F0:0x1F4] = struct.pack(">I", total_size)

    return bytes(header) + code


# ======================================================================
# e-Activity 文档 -> g2e / g1e
# ======================================================================
# e-Activity（.g2e / .g1e）是 fx-9860G 系的「活动文档」：文本 + 公式，在计算器
# eActivity 主菜单里打开。g1e 与 g2e 字节结构完全相同，仅扩展名不同（.g2e 是
# GII/GIII 原生格式，作为默认更安全）。
#
# 容器布局（0x00..0x67 固定前缀 + @EACT/EACT1 分区 + 目录 + 单元），以及公式的
# FONTCHARACTER 编码，均按 EactMaker 官方输出逆向并逐字节核对（实现来源
# navarroaxel/casio-eactgen-py，码表来自 Cahute 项目 chars.toml）。
#
# 输入：UTF-8 文本文件，每行 = 一条 eActivity 行。行内空格【保留】（与 BASIC 路径
# 不同，eActivity 文本里的空格是有意义内容）。支持轻量 LaTeX 风格标记：
#   \frac{a}{b}     堆叠分式           \sqrt{x}            平方根
#   \abs{x}         绝对值             \int{a}{b}{c}       积分
#   \log{a}{b}      log 底 a 真数 b    \sum{a}{b}{c}{d}    求和
#   \mat{a&b}{c&d}  矩阵               \diff{a}{b} 微分
#   \note{标题}{正文} 便签条            ^2 / ^{n+1}        上标
#   _v / _{12}      下标(仅数字/字母/+/-)   \nabla \alpha ...  LaTeX 符号名
#   ∇ ∂ ∞ ≤ ≥ ≠ × ÷ ° ¹ ² ³ 希腊字母 … 直接输入 Unicode

EACT_TYPE = 0x49                    # e-Activity 文件类型标识（非取反值）
_EACT_FORMATS = ("g2e", "g1e")

# eActivity 固定 0x00..0x67 前缀（EactMaker 输出，逐字节核对；大小/校验字段由
# _eact_fix_header 回填，其余字节恒定）。
_EACT_PREFIX = bytes.fromhex(
    "aaacbdaf90889a8db6ffefffefff0000"   # 0x00 签名(取反) + 类型 + control
    "00000000000000000000000000000000"   # 0x10 ~filesize + 0x14 字节（后填）
    "00000000000000380001020002020201"   # 0x20 filesize(后填) + 0x24=38 + 常量
    "000000001000142a3f02c00000002830"   # 0x30 常量
    "00000000010201010103010101010101"   # 0x40 常量
    "01010101010100000000000000000000"   # 0x50 常量
    "0000000000000000"                   # 0x60 常量
)

# --- 编码：Unicode（+ 轻量标记） -> FONTCHARACTER 字节 ----------------------
# 单字节码 + 双字节码（0x7F/0xE5/0xE6/0xE7 引导）。ASCII 0x20-0x7E 直接透传
# （见 _eact_char），因此此表只收录非 ASCII 字符。
EACT_CHAR_MAP = {
    # 希腊字母（9860 双字节区；Σ 后有 0xE552 空位、ς 插在 σ 与 τ 之间，故不连续）
    "Α": 0xE540, "Β": 0xE541, "Γ": 0xE542, "Δ": 0xE543, "Ε": 0xE544,
    "Ζ": 0xE545, "Η": 0xE546, "Θ": 0xE547, "Ι": 0xE548, "Κ": 0xE549,
    "Λ": 0xE54A, "Μ": 0xE54B, "Ν": 0xE54C, "Ξ": 0xE54D, "Ο": 0xE54E,
    "Π": 0xE54F, "Ρ": 0xE550, "Σ": 0xE551, "Τ": 0xE553, "Υ": 0xE554,
    "Φ": 0xE555, "Χ": 0xE556, "Ψ": 0xE557, "Ω": 0xE558,
    "α": 0xE640, "β": 0xE641, "γ": 0xE642, "δ": 0xE643, "ε": 0xE644,
    "ζ": 0xE645, "η": 0xE646, "θ": 0xE647, "ι": 0xE648, "κ": 0xE649,
    "λ": 0xE64A, "μ": 0xE64B, "ν": 0xE64C, "ξ": 0xE64D, "ο": 0xE64E,
    "π": 0xE64F, "ρ": 0xE650, "σ": 0xE651, "ς": 0xE652, "τ": 0xE653,
    "υ": 0xE654, "φ": 0xE655, "χ": 0xE656, "ψ": 0xE657, "ω": 0xE658,
    # 数学符号
    "∂": 0xE6B9, "∇": 0xE6DA, "▽": 0xE6DA, "∞": 0x7F53, "ℇ": 0xE5B0,
    "∫": 0xE6BB, "√": 0x86, "≈": 0xE6B1, "·": 0xE5A7,
    "×": 0xA9, "÷": 0xB9, "≤": 0x10, "≥": 0x12, "≠": 0x11, "°": 0x9C,
    "⇒": 0x13,
    # 上标字面字形（¹ ² ³；更高次幂请用 ^ 标记）
    "¹": 0xE5C1, "²": 0xE5C2, "³": 0xE5C3,
}

# EactMaker 对个别字符用「非表默认」码：ASCII 的 + 用加法运算符码 0x89（而非 0x2B）。
EACT_OVERRIDE = {"+": 0x89}

# LaTeX 风格符号名 -> Unicode（先替换，再走 EACT_CHAR_MAP 编码）
EACT_LATEX = {
    r"\nabla": "∇", r"\del": "∇", r"\partial": "∂",
    r"\alpha": "α", r"\beta": "β", r"\gamma": "γ", r"\delta": "δ",
    r"\epsilon": "ε", r"\varepsilon": "ε", r"\zeta": "ζ", r"\eta": "η",
    r"\theta": "θ", r"\iota": "ι", r"\kappa": "κ", r"\lambda": "λ",
    r"\mu": "μ", r"\nu": "ν", r"\xi": "ξ", r"\pi": "π", r"\rho": "ρ",
    r"\sigma": "σ", r"\tau": "τ", r"\phi": "φ", r"\chi": "χ",
    r"\psi": "ψ", r"\omega": "ω",
    r"\Gamma": "Γ", r"\Delta": "Δ", r"\Theta": "Θ", r"\Lambda": "Λ",
    r"\Pi": "Π", r"\Sigma": "Σ", r"\Phi": "Φ", r"\Omega": "Ω",
    r"\bolde;": "ℇ", r"\infty": "∞", r"\times": "×",
    r"\div": "÷", r"\le": "≤", r"\ge": "≥", r"\ne": "≠", r"\degree": "°",
}

# 无 Unicode 单字形（或合成序列）的 Casio 专有字形：直接 -> FONTCHARACTER 码。
# 按最长优先匹配，避免 \subs0; 被当作裸 \。
EACT_RAW_SEQ = [
    ("\\subs0;", 0xE5CD), ("\\subs1;", 0xE5CE), ("\\subs2;", 0xE5CF),
    ("\\supr3;", 0xE5DF), ("\\s10;", 0xB5), ("\\sE;", 0x0F),
    ("\\nvB;", 0xE5B5), ("\\nvR;", 0xE5A1), ("\\nvL;", 0xE5B7),
    ("\\nvEq;", 0xE5B8), ("\\nvLt;", 0xE5B9), ("\\nvGt;", 0xE5BA),
    ("\\nvLE;", 0xE5BB), ("\\nvGE;", 0xE5BC),
    ("\\boldP;", 0xE5B1), ("\\boldr;", 0xE5B2), ("\\boldX;", 0xE5B3),
    ("\\boldY;", 0xE5B4), ("\\serifr;", 0xCD), ("\\lgComma;", 0xE5BD),
    ("x̅", 0xC2), ("y̅", 0xC3), ("x̂", 0xCB), ("ŷ", 0xCC),
    ("p̂", 0x7FC7), ("⁻¹", 0xE5CA), ("ŷ", 0xCC),
]

# 自然显示（natural display）结构码
_POWER = 0xA8                    # Power（^）
_SUP_OPEN, _SUP_CLOSE = 0x1A, 0x1B
_GROUP_OPEN, _GROUP_CLOSE = 0x1A, 0x1B
_FRAC_PREFIX = [0xBB, 0x1D]
_FRAC_SUFFIX = [0x1E]
_SQRT = 0x86

# Unicode 粗分数字形 -> (分子, 分母)
_VULGAR = {
    "½": ("1", "2"), "⅓": ("1", "3"), "⅔": ("2", "3"),
    "¼": ("1", "4"), "¾": ("3", "4"), "⅕": ("1", "5"), "⅖": ("2", "5"),
    "⅗": ("3", "5"), "⅘": ("4", "5"), "⅙": ("1", "6"), "⅚": ("5", "6"),
    "⅛": ("1", "8"), "⅜": ("3", "8"), "⅝": ("5", "8"), "⅞": ("7", "8"),
    "⅐": ("1", "7"), "⅑": ("1", "9"), "⅒": ("1", "10"),
}

# \note 便签条：嵌套 @RUNMAT/TEXT1 子容器（类型 0x06 单元）的固定模板片段，
# 从真实 EactMaker 输出逐字节捕获。
_NOTE_PREFIX16 = b"\x40\x45\x41\x43\x54" + bytes(8) + b"\x0a\x00\x00"
_NOTE_NESTED_HEADER = bytes.fromhex(
    "0000003800010200020002000000000000001c2a"
    "3f02c00000002830000000000101020101010301010101010101010101010100"
    "00000000000000000000000000000000")
_NOTE_RUNMAT = bytes.fromhex("405255 4e4d415400".replace(" ", "")) + bytes.fromhex("00000001")
_NOTE_TEXT1 = bytes.fromhex("5445585431000000") + bytes.fromhex("00000014")
_NOTE_ITEM = bytes.fromhex("d4000003" "00000001" "8100000c" "00000000")


def _eact_push(out, code):
    out += ([code >> 8, code & 0xFF] if code > 0xFF else [code])


def _eact_read_group(text, i):
    """text[i] 必须是 '{'；返回 (组内文本, 闭括号后下标)，支持 {} 嵌套。"""
    assert text[i] == "{"
    depth = 0
    for j in range(i, len(text)):
        if text[j] == "{":
            depth += 1
        elif text[j] == "}":
            depth -= 1
            if depth == 0:
                return text[i + 1:j], j + 1
    raise ValueError("标记里的 { } 不配对")


def _eact_subscript(text, out):
    """下标：数字 -> 0xE5(D0+d)，+/- -> 0xE5DB/DC，字母 -> 0xE7|ord。

    FONTCHARACTER 只有数字、+、-、大小写字母有独立下标字形；小数点 '.' 等
    ASCII 标点若被硬塞进 0xE7 引导字节，真机会显示成 "[lbf]" 之类的占位符，
    故此处显式报错（下标里不能写小数）。"""
    for ch in text:
        if ch.isdigit():
            out += [0xE5, 0xD0 + int(ch)]
        elif ch in "+-":
            out += [0xE5, 0xDB if ch == "+" else 0xDC]
        elif ch.isalpha() and ord(ch) < 0x80:
            out += [0xE7, ord(ch)]
        else:
            raise ValueError(f"该字符没有下标形式：{ch!r}（下标仅支持数字、+、-、大小写字母）")


def _eact_fraction(num, den, out):
    r"""堆叠分式：BB 1D [1A num 1B][1A den 1B] 1E（½ 等粗分数字形与 \frac 共用）。"""
    out += _FRAC_PREFIX
    out += [_GROUP_OPEN] + _eact_run(num) + [_GROUP_CLOSE]
    out += [_GROUP_OPEN] + _eact_run(den) + [_GROUP_CLOSE]
    out += _FRAC_SUFFIX


def _eact_char(ch, out):
    """单个字符 -> FONTCHARACTER 字节（ASCII 透传；符号走 EACT_CHAR_MAP）。"""
    if ch in _VULGAR:
        num, den = _VULGAR[ch]
        _eact_fraction(num, den, out)
        return
    if ch in EACT_OVERRIDE:
        _eact_push(out, EACT_OVERRIDE[ch])
        return
    o = ord(ch)
    if 0x20 <= o <= 0x7E:
        code = o
    elif ch in EACT_CHAR_MAP:
        code = EACT_CHAR_MAP[ch]
    else:
        raise ValueError(f"无 CASIO 映射：U+{o:04X} {ch!r}")
    _eact_push(out, code)


def _eact_run(text):
    r"""解析标记文本 -> 字节列表（递归，处理 \frac \sqrt \int ^ _ 等）。"""
    out = []
    i = 0
    n = len(text)
    while i < n:
        raw = next(((seq, code) for seq, code in EACT_RAW_SEQ if text.startswith(seq, i)), None)
        if raw is not None:
            _eact_push(out, raw[1])
            i += len(raw[0])
            continue
        if text.startswith(r"\frac{", i):
            num, j = _eact_read_group(text, i + 5)
            if j >= n or text[j] != "{":
                raise ValueError(r"\frac{a}{b} 需要第二个 {..} 组")
            den, i = _eact_read_group(text, j)
            _eact_fraction(num, den, out)
            continue
        if text.startswith(r"\sqrt{", i):
            body, i = _eact_read_group(text, i + 5)
            out += [_SQRT, 0x1D, _GROUP_OPEN] + _eact_run(body) + [_GROUP_CLOSE]
            out += _FRAC_SUFFIX
            continue
        if text.startswith(r"\int{", i):
            a, j = _eact_read_group(text, i + 4)
            b, j = _eact_read_group(text, j)
            c, i = _eact_read_group(text, j)
            out += [0x8D, _GROUP_OPEN]
            out += _eact_run(c) + [0x1C]
            out += _eact_run(b) + [0x1C]
            out += _eact_run(a) + [_GROUP_CLOSE]
            continue
        if text.startswith(r"\abs{", i):
            body, i = _eact_read_group(text, i + 4)
            out += [0x97, 0x1D, _GROUP_OPEN] + _eact_run(body) + [_GROUP_CLOSE, 0x1E]
            continue
        if text.startswith(r"\log{", i):
            a, j = _eact_read_group(text, i + 4)
            b, i = _eact_read_group(text, j)
            out += [0x7F, 0x85, _GROUP_OPEN] + _eact_run(a)
            out += [0x1C] + _eact_run(b) + [_GROUP_CLOSE]
            continue
        if text.startswith(r"\diff2{", i):
            a, j = _eact_read_group(text, i + 6)
            b, i = _eact_read_group(text, j)
            out += [0x7F, 0x27, _GROUP_OPEN] + _eact_run(a)
            out += [0x1C] + _eact_run(b) + [_GROUP_CLOSE]
            continue
        if text.startswith(r"\diff{", i):
            a, j = _eact_read_group(text, i + 5)
            b, i = _eact_read_group(text, j)
            out += [0x7F, 0x26, _GROUP_OPEN] + _eact_run(a)
            out += [0x1C] + _eact_run(b) + [_GROUP_CLOSE]
            continue
        if text.startswith(r"\sum{", i):
            count, j = _eact_read_group(text, i + 4)
            var, j = _eact_read_group(text, j)
            start, j = _eact_read_group(text, j)
            expr, i = _eact_read_group(text, j)
            out += [0x7F, 0x29, _GROUP_OPEN] + _eact_run(expr)
            out += [0x1C] + _eact_run(var)
            out += [0x1C] + _eact_run(start)
            out += [0x1C] + _eact_run(count) + [_GROUP_CLOSE]
            continue
        if text.startswith(r"\mat{", i):
            rows = []
            j = i + 4
            while j < len(text) and text[j] == "{":
                r, j = _eact_read_group(text, j)
                rows.append(r)
            i = j
            out += [0x7F, 0x5D, 0xA4]
            for r in rows:
                out += [0xA4]
                for ci, cell in enumerate(r.split("&")):
                    if ci:
                        out += [0x1C]
                    out += _eact_run(cell)
                out += [0xB4]
            out += [0xB4]
            continue
        ch = text[i]
        if ch == "^":
            if i + 1 >= n:
                raise ValueError("^ 后缺少上标")
            if text[i + 1:i + 2] == "{":
                body, i = _eact_read_group(text, i + 1)
            else:
                body, i = text[i + 1:i + 2], i + 2
            out.append(_POWER)
            out += [_SUP_OPEN] + _eact_run(body) + [_SUP_CLOSE]
            continue
        if ch == "_":
            if i + 1 >= n:
                raise ValueError("_ 后缺少下标")
            if text[i + 1:i + 2] == "{":
                body, i = _eact_read_group(text, i + 1)
            else:
                body, i = text[i + 1:i + 2], i + 2
            _eact_subscript(body, out)
            continue
        _eact_char(ch, out)
        i += 1
    return out


def _eact_encode(text):
    """Unicode 文本 + 标记 -> FONTCHARACTER 字节。"""
    for k, v in sorted(EACT_LATEX.items(), key=lambda kv: -len(kv[0])):
        text = text.replace(k, v)
    return bytes(_eact_run(text))


def _eact_encode_line(line):
    r"""编码一条 eActivity 行，返回 (单元字节, 是否便签)。\note{标题}{正文} 为便签。"""
    if line.startswith(r"\note{"):
        title, j = _eact_read_group(line, 5)
        body, _ = _eact_read_group(line, j)
        if body == "":
            print(f"警告：\\note{{{title}}}{{}} 正文为空——EactMaker 不会生成空便签，"
                  f"请给它一些内容。", file=sys.stderr)
        return _eact_note_content(_eact_encode(title), _eact_encode(body)), True
    return _eact_encode(line), False


def _eact_pad4(n):
    return (4 - n % 4) % 4


def _eact_note_content(title_bytes, body_bytes):
    r"""构造 \note 单元内容（类型 0x06）。build_eact 负责整体 4 字节对齐。"""
    tr = title_bytes + b"\x00"
    tr += b"\x00" * _eact_pad4(len(tr))
    body_cell_len = len(body_bytes) + 1 + _eact_pad4(len(body_bytes) + 1)
    rm = 0x20 + body_cell_len
    tx = rm - 0x14
    content = (_NOTE_PREFIX16 + tr + b"\xab\xcd\xef\x89" + b"\x00\x00\x00\x00"
               + _NOTE_NESTED_HEADER
               + _NOTE_RUNMAT + rm.to_bytes(4, "big")
               + _NOTE_TEXT1 + tx.to_bytes(4, "big")
               + _NOTE_ITEM + body_bytes)
    plen = len(content) + 1
    plen += _eact_pad4(plen) + 4
    mark = 16 + len(tr)
    outsz = plen - (mark + 8)
    return content[:mark + 4] + outsz.to_bytes(4, "big") + content[mark + 8:]


def _eact_fix_header(buf):
    """回填标准头大小/校验字段（在 _EACT_PREFIX 基础上修正，与真实样本一致）。"""
    b = bytearray(buf)
    size = len(b)
    b[0x20:0x24] = size.to_bytes(4, "big")
    b[0x10:0x14] = ((~size) & 0xFFFFFFFF).to_bytes(4, "big")
    b[0x0E] = (~(size + 0x41)) & 0xFF
    b[0x0F] = 0xFE
    b[0x14] = (0x147 - size) & 0xFF
    return bytes(b)


def build_eact(title, lines_bytes, note_flags=None):
    """把 eActivity 各行的已编码字节组装成 .g2e/.g1e 文件（与 EactMaker 输出一致）。

    布局：
      0x00..0x67  固定前缀（_EACT_PREFIX）；大小/校验由 _eact_fix_header 回填
      0x68..0x77  '@EACT' 条目：name8 + 00000001 + u32(filesize-0x78)
      0x78..0x87  'EACT1' 条目：name8 + 00000014 + u32(filesize-0x8C)
      0x88..0x8B  d4 00 00 66
      0x8C..0x8F  u32(单元数) = 行数 + 1（标题横幅占一行）
      0x90..      目录：每条 4 字节 = 类型 + u24(相对 0x8C 的偏移)
      +4          00 00 00 00
      内容：      横幅（======TITLE======），之后每行一个单元，连续存放。
                  标题单元 0x07；文本行 0x81；便签 0x06。单元 = 内容 + 0x00，
                  补齐到 4 字节边界（便签额外再加 4 个 0x00）。
    """
    BASE = 0x8C
    n = len(lines_bytes) + 1
    note_flags = note_flags or [False] * len(lines_bytes)

    def pad_cell(content, is_note):
        blob = bytes(content) + b"\x00"
        blob += b"\x00" * _eact_pad4(len(blob))
        if is_note:
            blob += b"\x00\x00\x00\x00"
        return blob

    title8 = title.encode("ascii", "replace").decode("ascii")[:8].ljust(8)
    banner = ("=" * 6 + title8 + "=" * 7).encode("ascii")
    cells = [(0x07, banner)] + [
        (0x06 if note_flags[k] else 0x81, lines_bytes[k])
        for k in range(len(lines_bytes))
    ]

    content_start = 0x90 + 4 * n + 4
    directory = bytearray()
    content = bytearray()
    pos = content_start
    for typ, c in cells:
        rel = pos - BASE
        directory += bytes([typ, (rel >> 16) & 0xFF, (rel >> 8) & 0xFF, rel & 0xFF])
        blob = pad_cell(c, typ == 0x06)
        content += blob
        pos += len(blob)

    body = bytearray()
    body += b"\x40\x45\x41\x43\x54\x00\x00\x00" + b"\x00\x00\x00\x01" + b"\x00\x00\x00\x00"  # @EACT
    body += b"\x45\x41\x43\x54\x31\x00\x00\x00" + b"\x00\x00\x00\x14" + b"\x00\x00\x00\x00"  # EACT1
    body += b"\xd4\x00\x00\x66" + n.to_bytes(4, "big")
    body += directory
    body += b"\x00\x00\x00\x00"
    body += content

    out = bytearray(_EACT_PREFIX + body)
    size = len(out)
    out[0x74:0x78] = (size - 0x78).to_bytes(4, "big")
    out[0x84:0x88] = (size - 0x8C).to_bytes(4, "big")
    return _eact_fix_header(bytes(out))


# ======================================================================
# 查看 / 校验
# ======================================================================
def dump_file(path):
    """打印 g1m / g1a 文件头的关键字段，便于核对。"""
    data = open(path, "rb").read()
    if len(data) < 0x20:
        raise ValueError("文件过短，不是有效的 Casio 文件")

    hdr = bytes(b ^ 0xFF for b in data[:0x20])        # 还原非取反形态
    magic = hdr[:8]
    mcs_type = hdr[8]
    control1 = hdr[14]
    control2 = hdr[20]
    size_be1 = struct.unpack(">I", hdr[16:20])[0]
    checksum = struct.unpack(">H", hdr[22:24])[0]
    objects = struct.unpack(">H", hdr[30:32])[0]

    print(f"文件: {path}  ({len(data)} 字节)")
    print(f"  magic(还原) : {magic!r}")
    print(f"  类型标识    : 0x{mcs_type:02X}   (g1m/g2m=31 g3m=75 g1a=F3 g1e/g2e=49)")
    print(f"  文件大小    : {size_be1}  (实际 {len(data)})")
    print(f"  control1/2  : 0x{control1:02X} / 0x{control2:02X}")
    print(f"  校验(0x16)  : 0x{checksum:04X}")
    print(f"  对象数量    : {objects}")

    if mcs_type in (0x31, 0x32, 0x75):
        if len(data) >= 0x4C and data[0x20:0x27] == b"PROGRAM":
            name = data[0x3C:0x44].split(b"\x00", 1)[0].decode("ascii", "replace")
            dsize = struct.unpack(">I", data[0x45:0x49])[0]
            print(f"  分区        : PROGRAM")
            print(f"  程序名      : {name}")
            print(f"  正文长度    : {dsize}")
        else:
            print("  (未识别出 PROGRAM 分区，可能是其它数据类型)")
    elif mcs_type == 0xF3:
        if len(data) >= G1A_HEADER_SIZE:
            internal = data[0x20:0x28].split(b"\x00", 1)[0].decode("ascii", "replace")
            version = data[0x30:0x3A].decode("ascii", "replace")
            date = data[0x3C:0x4A].decode("ascii", "replace")
            name = data[0x1D4:0x1DC].split(b"\x00", 1)[0].decode("ascii", "replace")
            print(f"  g1a 内部名  : {internal}")
            print(f"  显示名      : {name}")
            print(f"  版本        : {version}")
            print(f"  构建日期    : {date}")
            print(f"  机器码大小  : {len(data) - G1A_HEADER_SIZE} 字节")
    elif mcs_type == 0x49:
        title = "?"
        n = 0
        if len(data) >= 0x90:
            n = struct.unpack(">I", data[0x8C:0x90])[0]
        t = data.find(b"======")
        if t >= 0:
            title = data[t + 6:t + 14].split(b"=", 1)[0].decode("ascii", "replace")
        print(f"  e-Activity 标题 : {title}")
        print(f"  单元数(含横幅)  : {n}")
        print(f"  正文行数        : {n - 1 if n else 0}")
    else:
        print("  (未知类型)")

    if size_be1 != len(data):
        print(f"  [!] 头内大小 {size_be1} 与实际大小 {len(data)} 不一致！")
    else:
        print("  [OK] 大小字段一致")


# ======================================================================
# 自检：对照真实空程序样本逐字节核对
# ======================================================================
_REF_G1M = bytes.fromhex(
    "AA AC BD AF 90 88 9A 8D CE FF EF FF EF FF 66 FE"
    "FF FF FF A7 EF 00 00 00 00 00 00 00 00 00 FF FE"
    "50 52 4F 47 52 41 4D 00 00 00 00 00 00 00 00 00"
    "00 00 00 01 73 79 73 74 65 6D 00 00 41 00 00 00"
    "00 00 00 00 01 00 00 00 0C 00 00 00 00 00 00 00"
    "00 00 00 00 00 00 00 00"
)
_REF_G3M = bytes.fromhex(
    "AA AC BD AF 90 88 9A 8D 8A FF EF FF EF FF 66 FE"
    "FF FF FF A7 EF 01 00 00 00 00 00 00 49 2C FF FE"
    "50 52 4F 47 52 41 4D 00 00 00 00 00 00 00 00 00"
    "00 00 00 01 73 79 73 74 65 6D 00 00 41 00 00 00"
    "00 00 00 00 01 00 00 00 0C 00 00 00 00 00 00 00"
    "00 00 00 00 00 00 00 18"
)


def selftest():
    ok = True
    g1m = build_basic("A", b"\x00" * 12, "g1m")
    g3m = build_basic("A", b"\x00" * 11 + b"\x18", "g3m")
    for label, got, ref in (("g1m", g1m, _REF_G1M), ("g3m", g3m, _REF_G3M)):
        if got == ref:
            print(f"  [OK] {label} 与真实样本一致 ({len(got)} 字节)")
        else:
            ok = False
            print(f"  [FAIL] {label} 不一致！")
            for i in range(max(len(got), len(ref))):
                g = got[i] if i < len(got) else None
                r = ref[i] if i < len(ref) else None
                if g != r:
                    print(f"    首个差异 @0x{i:02X}: got={g:02X} ref={r:02X}")
                    break
    return ok


# ======================================================================
# 命令行入口
# ======================================================================
def _ext(path):
    return os.path.splitext(path)[1].lower().lstrip(".")


def main(argv):
    argv = argv[1:]

    # 模式：--dump / --selftest
    if argv and argv[0] == "--dump":
        if len(argv) < 2:
            print("用法：python 001.py --dump <file>")
            return 1
        dump_file(argv[1])
        return 0
    if argv and argv[0] == "--selftest":
        print("自检：")
        return 0 if selftest() else 1

    # 解析位置参数与 --key value 选项（值跟随在选项之后）
    positional = []
    opts = {}
    i = 0
    while i < len(argv):
        a = argv[i]
        if a.startswith("--"):
            if i + 1 < len(argv) and not argv[i + 1].startswith("--"):
                opts[a] = argv[i + 1]
                i += 2
            else:
                opts[a] = True
                i += 1
        else:
            positional.append(a)
            i += 1

    if len(positional) < 2:
        print(__doc__)
        return 1

    source, output = positional[0], positional[1]
    name = positional[2] if len(positional) >= 3 else os.path.splitext(os.path.basename(output))[0]
    fmt = _ext(output)

    if fmt in _MCS_FORMATS:
        text = open(source, "r", encoding="utf-8").read()
        try:
            program_data = encode_program(text)
        except ValueError as e:
            print(f"编译失败：{e}", file=sys.stderr)
            return 1
        data = build_basic(name, program_data, fmt)
        open(output, "wb").write(data)
        print(f"已生成 {output}  [{fmt.upper()} 程序：{name}，正文 {len(program_data)} 字节]")
        if fmt in ("g1r", "g2r"):
            print(f"[!] {fmt} 仅供 FA-124 读取，fx-9860GII 计算器本身不导入；"
                  f"要传到计算器请用 .g1m/.g2m。", file=sys.stderr)
        elif fmt == "g3m":
            print("[!] g3m 是 fx-CG/Prizm 格式（类型 0x75），fx-9860GII 无法导入。",
                  file=sys.stderr)

    elif fmt == "g1a":
        code = open(source, "rb").read()
        data = build_g1a(name, code,
                         icon=opts.get("--icon"),
                         internal=opts.get("--internal"),
                         version=opts.get("--version", "01.00.0000"),
                         date=opts.get("--date"))
        open(output, "wb").write(data)
        print(f"已生成 {output}  [g1a Add-in：{name}，机器码 {len(code)} 字节]")

    elif fmt in _EACT_FORMATS:
        text = open(source, "r", encoding="utf-8").read()
        lines = text.replace("\r\n", "\n").replace("\r", "\n").split("\n")
        while lines and lines[-1].strip() == "":     # 去掉末尾空行
            lines.pop()
        pairs = [_eact_encode_line(ln) for ln in lines]
        data = build_eact(name, [p[0] for p in pairs], [p[1] for p in pairs])
        open(output, "wb").write(data)
        print(f"已生成 {output}  [e-Activity：{name}，{len(pairs)} 行，{len(data)} 字节]")

    else:
        print(f"不支持的输出格式：.{fmt}")
        print("支持的输出：g1m / g2m / g3m / g1r / g2r / g1a / g2e / g1e")
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
