#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
gen_icon.py —— 生成 SOIL add-in 的 30x17 单色图标 assets-fx/icon.png

设计：路堤（梯形，含顶边/左右边坡/基底）+ 地面以下两条分层线，
     象征「土力学 / 边坡与分层地基」。纯线稿、1px 描边，30x17 小尺寸下清晰。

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

    # 路堤（梯形）外轮廓
    d.line([(11, 3), (19, 3)], fill=0)   # 顶边
    d.line([(11, 3), (3, 11)], fill=0)   # 左坡
    d.line([(19, 3), (27, 11)], fill=0)  # 右坡
    d.line([(3, 11), (27, 11)], fill=0)  # 基底 / 地表

    # 路堤内一条水平线（分层填充示意）
    d.line([(8, 6), (22, 6)], fill=0)

    # 地面以下两条分层线
    d.line([(3, 13), (27, 13)], fill=0)
    d.line([(3, 15), (27, 15)], fill=0)

    os.makedirs(os.path.dirname(OUT), exist_ok=True)
    img.save(OUT)
    print(f"已写出 {OUT}  ({W}x{H}, mode={img.mode})")


if __name__ == "__main__":
    main()
