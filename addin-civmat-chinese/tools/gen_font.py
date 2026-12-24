#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
gen_font.py —— 生成 gint (topti) 自定义中文字体 font.c（双字号版）

为中文版土木材料 Add-in 生成两套字体：
  g_civ_font12 —— 正文 12x12（10 字/行 x 5 行/屏）
  g_civ_font16 —— 标题 16x16（8 字/行 x 4 行/屏）
两套字体共用同一字符集与块表，反向映射表 g_zh_map（真实码点升序）供 C 端
zh_text() 运行时把 UTF-8 中文重映射到私用区再交给 dtext。

关键设计：gint 的 font_t.block_count 是 uint8_t（最多 255 块），散落的中文
字符会各占一块、远超 255。因此把**所有非 ASCII 字符重映射到一个连续的私用区
U+E000..**（一个块），ASCII 保持真实码点 0x20..0x7E（一个块），整套字体只
有 2 个块。

用法（在 WSL 里跑，需 PIL + 等线字体）：
  python3 tools/gen_font.py                 # 自动扫描 src/*.c src/*.h 里的非 ASCII 字符
  python3 tools/gen_font.py "土木材料"       # 只渲染指定字符（spike 用）

输出：src/font.c
"""

import os
import sys

from PIL import Image, ImageDraw, ImageFont

# ---- 配置 ----
FONT_PATH = "/mnt/c/Windows/Fonts/Deng.ttf"   # 等线（DengXian），GB18030 全字符集
FALLBACK_FONTS = [
    "/mnt/c/Windows/Fonts/msyh.ttc",
    "/mnt/c/Windows/Fonts/simhei.ttf",
    "/mnt/c/Windows/Fonts/simsun.ttc",
]
TARGETS = (12, 16)   # 正文 12x12、标题 16x16
SCALE = 2            # 2x 超采样
THRESHOLD = 128      # 二值化阈值（0 黑 / 255 白）
SRC_DIR = "src"
OUT_PATH = "src/font.c"

ASCII_LO, ASCII_HI = 0x20, 0x7E   # 可打印 ASCII（含空格）
PRIVATE_BASE = 0xE000              # 私用区起点（非 ASCII 字符重映射到这里）


def find_font():
    if os.path.exists(FONT_PATH):
        return FONT_PATH
    for p in FALLBACK_FONTS:
        if os.path.exists(p):
            return p
    raise SystemExit("未找到可用中文字体，请设置 FONT_PATH")


def scan_charset(dirs):
    """扫描源文件里的非 ASCII 码点。"""
    chars = set()
    for d in dirs:
        if not os.path.isdir(d):
            continue
        for root, _, files in os.walk(d):
            for fn in files:
                if not fn.endswith((".c", ".h")):
                    continue
                p = os.path.join(root, fn)
                with open(p, "rb") as f:
                    text = f.read().decode("utf-8", "ignore")
                for ch in text:
                    if ord(ch) >= 0x80:
                        chars.add(ch)
    return chars


def minpool(img, target):
    """最小池化降采样：取每个 scale×scale 块的最深色像素。

    相比 NEAREST（只采偶数行，漏掉奇数位置的细笔画）和 LANCZOS/BOX（把细
    笔画平均成浅灰），最小池化保证块内只要有任一黑像素，输出就是黑的，
    这样「一」这类单横画、小数点等细笔画都不会消失。
    """
    scale = img.width // target
    out = Image.new("L", (target, target), 255)
    spx = img.load()
    opx = out.load()
    for y in range(target):
        for x in range(target):
            m = 255
            for dy in range(scale):
                for dx in range(scale):
                    v = spx[x * scale + dx, y * scale + dy]
                    if v < m:
                        m = v
            opx[x, y] = m
    return out


def render_glyph(ch, font_path, target, scale):
    """渲染单个字符为 target x target 的二值图（Image, 0=黑 255=白）。"""
    size = target * scale
    font = ImageFont.truetype(font_path, size)
    img = Image.new("L", (size, size), 255)
    d = ImageDraw.Draw(img)

    if ch in (" ", "\u00a0"):
        return Image.new("L", (target, target), 255)

    bbox = d.textbbox((0, 0), ch, font=font)
    w = bbox[2] - bbox[0]
    h = bbox[3] - bbox[1]
    x = (size - w) // 2 - bbox[0]
    y = (size - h) // 2 - bbox[1]
    d.text((x, y), ch, font=font, fill=0)

    img = minpool(img, target)
    img = img.point(lambda p: 0 if p < THRESHOLD else 255)
    return img


def glyph_bits(img, target):
    """target×target 二值图 -> topti 位图（MSB 优先、行优先、32 位对齐）。"""
    nlong = (target * target + 31) // 32
    bits = bytearray(nlong * 4)
    px = img.load()
    offset = 0
    for y in range(target):
        for x in range(target):
            if px[x, y] < 128:   # 黑
                bits[offset >> 3] |= (0x80 >> (offset & 7))
            offset += 1
    return bytes(bits)


def _emit_u32_array(lines, name, words):
    # 注意：不要 static。g_zh_map 会被 ui.c 跨文件引用；blocks/data 在 font.c
    # 内通过结构体引用。非 static 的 const 数组落在 .rodata（flash），不占 RAM。
    lines.append(f"const uint32_t {name}[] = {{")
    line = "   "
    for w in words:
        s = f"0x{w:08X}u,"
        if len(line) + len(s) + 1 > 78:
            lines.append(line)
            line = "   "
        line += s + " "
    if line.strip():
        lines.append(line.rstrip())
    lines.append("};")
    lines.append("")


def main():
    args = [a for a in sys.argv[1:]]
    font_path = find_font()

    if args and not args[0].startswith("-"):
        chars = set(args[0])
    else:
        chars = scan_charset([SRC_DIR])

    ascii_cps = list(range(ASCII_LO, ASCII_HI + 1))                 # 0x20..0x7E
    nonascii_cps = sorted({ord(c) for c in chars if ord(c) >= 0x80})
    N = len(nonascii_cps)

    blocks = [(ASCII_LO, len(ascii_cps)), (PRIVATE_BASE, N)]
    glyph_order = [chr(cp) for cp in ascii_cps] + [chr(cp) for cp in nonascii_cps]

    print(f"字体: {font_path}")
    print(f"字符: ASCII {len(ascii_cps)} + 非ASCII {N} = {len(glyph_order)}  块数 {len(blocks)}")

    datasets = {}
    for target in TARGETS:
        data = bytearray()
        for ch in glyph_order:
            img = render_glyph(ch, font_path, target, SCALE)
            data += glyph_bits(img, target)
        datasets[target] = bytes(data)
        print(f"  {target}x{target}: 字形 {len(data)/1024:.1f} KiB")

    nlong12 = (TARGETS[0] * TARGETS[0] + 31) // 32   # 5
    nlong16 = (TARGETS[1] * TARGETS[1] + 31) // 32   # 8

    lines = []
    lines.append("/* 由 tools/gen_font.py 自动生成，勿手改。")
    lines.append(f" * 字体: {os.path.basename(font_path)}  字号 12/16  单色")
    lines.append(f" * 字符数 {len(glyph_order)}  块数 {len(blocks)}  每字形 {nlong12}/{nlong16} longword")
    lines.append(" * 非 ASCII 字符已重映射到私用区 0xE000..（见 g_zh_map）。")
    lines.append(" * 正文 g_civ_font12 (12x12)、标题 g_civ_font16 (16x16)，共用块表。")
    lines.append(" */")
    lines.append("#include <gint/display.h>")
    lines.append("")

    # blocks（两字号共用）
    _emit_u32_array(lines, "g_civ_blocks",
                    [(start << 12) | length for start, length in blocks])

    for target in TARGETS:
        data = datasets[target]
        words = []
        for i in range(0, len(data), 4):
            word = data[i:i + 4].ljust(4, b"\x00")
            words.append(int.from_bytes(word, "big"))
        _emit_u32_array(lines, f"g_civ_data{target}", words)

    # 反向映射表：真实码点升序 -> 私用区索引（两字号共用）
    _emit_u32_array(lines, "g_zh_map", nonascii_cps)

    lines.append(f"const int g_zh_count = {N};")
    lines.append("")

    for target in TARGETS:
        nlong = nlong12 if target == TARGETS[0] else nlong16
        lines.append(f"const font_t g_civ_font{target} = {{")
        lines.append("    .name = 0,")
        lines.append("    .mono = 1,")
        lines.append(f"    .line_height = {target},")
        lines.append(f"    .data_height = {target},")
        lines.append(f"    .block_count = {len(blocks)},")
        lines.append(f"    .glyph_count = {len(glyph_order)},")
        lines.append("    .char_spacing = 0,")
        lines.append("    .blocks = (void *)g_civ_blocks,")
        lines.append(f"    .data = (uint32_t *)g_civ_data{target},")
        lines.append(f"    .width = {target},")
        lines.append(f"    .storage_size = {nlong},")
        lines.append("};")
        lines.append("")

    out = "\n".join(lines)
    os.makedirs(os.path.dirname(OUT_PATH), exist_ok=True)
    with open(OUT_PATH, "w", encoding="utf-8") as f:
        f.write(out)

    total_kb = (sum(len(datasets[t]) for t in TARGETS)
                + len(blocks) * 4 + N * 4 + 64) / 1024.0
    print(f"已写出 {OUT_PATH}  (两套字形共 {sum(len(datasets[t]) for t in TARGETS)/1024:.1f} KiB, 总约 {total_kb:.1f} KiB)")


if __name__ == "__main__":
    main()
