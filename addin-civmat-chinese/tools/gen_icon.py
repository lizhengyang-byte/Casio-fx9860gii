#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
gen_icon.py —— 生成 CIVMAT add-in 的 30x17 单色图标 assets-fx/icon.png

设计：三个带对角线的立方体（混凝土试块/砌块）逐级升高 + 底部基线，
     象征「土木工程材料 / 试块堆叠」。粗线稿，30x17 小尺寸下清晰。

用法（在 WSL 里跑）：
  python3 tools/gen_icon.py

依赖：PIL。输出：assets-fx/icon.png（1-bit 单色 PNG，fxconv 可直接转 g1a 图标）。
"""

import os

from PIL import Image, ImageDraw

W, H = 30, 17
OUT = "assets-fx/icon.png"


def main():
    img = Image.new("1", (W, H), 1)   # 1=白 0=黑
    d = ImageDraw.Draw(img)

    # 三个立方体（方块轮廓 + 对角线），逐级升高
    cubes = [
        (4, 9, 10, 14),
        (12, 6, 18, 14),
        (20, 3, 26, 14),
    ]
    for x0, y0, x1, y1 in cubes:
        d.rectangle([x0, y0, x1, y1], outline=0)
        d.line([(x0, y0), (x1, y1)], fill=0)

    # 底部基线
    d.line([(3, 15), (27, 15)], fill=0)

    os.makedirs(os.path.dirname(OUT), exist_ok=True)
    img.save(OUT)
    print(f"已写出 {OUT}  ({W}x{H}, mode={img.mode})")


if __name__ == "__main__":
    main()
