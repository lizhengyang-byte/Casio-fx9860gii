"""
casio_compile.py
Casio fx-9860GII 程序编译 / 打包工具。支持：

  1. BASIC 文本源码  ->  g1r / g2r / g1m / g2m / g3m   （自己写的计算脚本）
  2. 已编译 SH 二进制 ->  g1a                            （高性能独立菜单工具 Add-in）

用法示例：
  # BASIC 脚本 -> 主存 / 存储内存程序（容器头已按公开逆向文档实现）
  python casio_compile.py myprog.txt myprog.g1m MYPROG
  python casio_compile.py myprog.txt myprog.g2m MYPROG
  python casio_compile.py myprog.txt myprog.g1r MYPROG

  # 已用 fxSDK 编译出的原始二进制（objcopy -O binary）-> g1a
  python casio_compile.py addin.bin addin.g1a MENU --icon icon.pbm --version 01.00.0000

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
     And/Or/Not、函数 Int/Intg/Frac 均已覆盖。未收录的指令（矩阵/绘图等）会
     退化为 ASCII 文本，真机上可能出错。
  2. 程序正文结构 = 8 字节密码 + 2 字节保留 + token 正文（行尾 0x0D，末行 0x00）。
     个别 FA-124 导出的文件在末行 0x00 后还带 2 字节尾部（疑似校验），本工具不
     生成；按 Cahute 解码逻辑该尾部非必需，计算器应能接受。
  3. g1m/g1r/g2m/g2r 类型字节统一为 0x31（MCS 内存文件，SimonLothar 文档 + 真实
     样本证实）；g3m=0x75。g2m 与 g1m 的区别仅在于是否含 SETUP/Alpha 存储组，
     对单个 BASIC 程序两者字节相同。
  4. g1a 只做「打包」（头 + 图标 + 已编译的 SH3/SH4 机器码），不含 C→SH 交叉编译；
     交叉编译请使用 fxSDK（gcc-sh3/sh4）。g1a 不可由 BASIC 文本直接生成。
  5. 仅供学习研究，不能替代 BIDE / FA-124 / 官方工具。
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


def encode_program(source_text: str, password: str = "") -> bytes:
    """把整个 BASIC 源码编码为 g1m 程序正文（含密码头）。

    布局（已对照真实 G1M 文件）：
      0x00  8 字节  密码（明文，不足补 0x00；无密码时为 8 个 0x00）
      0x08  2 字节  保留（0x00 0x00）
      0x0A  ...     程序正文：每行 token + 换行 0x0D，最后一行以 0x00 结尾
    """
    lines = source_text.replace("\r\n", "\n").replace("\r", "\n").split("\n")
    while lines and lines[-1] == "":     # 去掉末尾空行
        lines.pop()

    body = bytearray()
    if lines:
        for i, line in enumerate(lines):
            body.extend(tokenize_line(line))
            body.append(0x0D if i < len(lines) - 1 else 0x00)  # 末行用 0x00 收尾
    else:
        body.append(0x00)                # 空程序：仅一个终止符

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
    print(f"  类型标识    : 0x{mcs_type:02X}   (g1m/g2m=31 g3m=75 g1a=F3)")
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
        program_data = encode_program(text)
        data = build_basic(name, program_data, fmt)
        open(output, "wb").write(data)
        print(f"已生成 {output}  [{fmt.upper()} 程序：{name}，正文 {len(program_data)} 字节]")

    elif fmt == "g1a":
        code = open(source, "rb").read()
        data = build_g1a(name, code,
                         icon=opts.get("--icon"),
                         internal=opts.get("--internal"),
                         version=opts.get("--version", "01.00.0000"),
                         date=opts.get("--date"))
        open(output, "wb").write(data)
        print(f"已生成 {output}  [g1a Add-in：{name}，机器码 {len(code)} 字节]")

    else:
        print(f"不支持的输出格式：.{fmt}")
        print("支持的输出：g1m / g2m / g3m / g1r / g2r / g1a")
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
