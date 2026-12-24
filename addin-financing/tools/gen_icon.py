#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
gen_icon.py —— 生成 FINANCE add-in 的 30x17 单色图标 assets-fx/icon.png

设计：五根逐级升高的柱状图 + 底部基线，象征「投资 / 增长 / 工程经济」。
纯色块、1px 轮廓，30x17 小尺寸下清晰。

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

    # 五根逐级升高的柱（矩形色块，x0,x1,底y,顶y）
    bars = [
        (4, 6, 13, 9),
        (9, 11, 13, 7),
        (14, 16, 13, 5),
        (19, 21, 13, 3),
        (24, 26, 13, 1),
    ]
    for x0, x1, y0, y1 in bars:
        d.rectangle([x0, y1, x1, y0], fill=0)

    # 底部基线
    d.line([(3, 14), (27, 14)], fill=0)

    os.makedirs(os.path.dirname(OUT), exist_ok=True)
    img.save(OUT)
    print(f"已写出 {OUT}  ({W}x{H}, mode={img.mode})")


if __name__ == "__main__":
    main()
