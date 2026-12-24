#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
mixratio_calc.py —— 混凝土初步配合比设计 中文计算书生成器（PC 版）

方法严格依据《混凝土配合比设计计算笔记》六步法与《C30 框架柱（体积法）题解》：
  Step01 配置强度 fcu,0 = fcu,k + 1.645σ（σ 按表4.24：<C20→4.0、C25~C35→5.0、>C35→6.0）
  Step02 水泥实际强度 fce：实测优先；无实测 fce = γc·fce,g（表4.25：32.5→1.12、42.5→1.16、52.5→1.10）
  Step03 水胶比 W/B = αa·fce/(fcu,0+αa·αb·fce)（碎石 0.53/0.20，卵石 0.49/0.13），取两位小数
  Step04 用水量：表4.16 查表（坍落度四档 × 骨料 × 粒径）
  Step05 胶材 mb0 = mw0/(W/B) 取整数，与最小胶材用量比较取大
  Step06 砂率：表4.17 查区间（W/B 线性内插）取中值取整；坍落度>60 每+20mm 加1%；或题给
  Step07 砂石用量：质量法 / 绝对体积法（含气量 α=1% 固定）
  Step08 初步配合比汇总；Step09 试配调整（可选）

用法：
  python mixratio_calc.py                        # 交互输入
  python mixratio_calc.py --demo1                # 文档算例1：C30 碎石质量法
  python mixratio_calc.py --demo2                # 文档算例2：C30 框架柱体积法

输出：mixratio_report.md / mixratio_report.html（计算书，含查表与计算表）
纯标准库，双击即用。
"""

import sys
import datetime

# 表4.16 塑性混凝土用水量 kg/m3
# 行：坍落度 10-30 / 35-50 / 55-70 / 75-90
# 列：卵石 10,20,31.5,40 | 碎石 15,20,31.5,40
WATER = [
    [190, 170, 160, 150, 205, 185, 175, 165],
    [200, 180, 170, 160, 215, 195, 185, 175],
    [210, 190, 180, 170, 225, 205, 195, 185],
    [215, 195, 185, 175, 235, 215, 205, 195],
]
SLUMP_ROWS = [(10, 30), (35, 50), (55, 70), (75, 90)]

# 表4.17 砂率区间（%）
# 行：W/B 0.40 / 0.50 / 0.60 / 0.70
# 列：卵石 10,20,40 | 碎石 15,20,40
BS_LO = [
    [26, 25, 24, 30, 29, 27],
    [30, 29, 28, 33, 32, 30],
    [33, 32, 31, 36, 35, 33],
    [36, 35, 34, 39, 38, 36],
]
BS_HI = [
    [32, 31, 30, 35, 34, 32],
    [35, 34, 33, 38, 37, 35],
    [38, 37, 36, 41, 40, 38],
    [41, 40, 39, 44, 43, 41],
]


def sigma_auto(fcuk):
    return 4.0 if fcuk < 25.0 else (5.0 if fcuk <= 35.0 else 6.0)


def gc_auto(fceg):
    return {32.5: 1.12, 42.5: 1.16, 52.5: 1.10}.get(fceg, 0.0)


def water_col(agg, dmax):
    if agg == 1:   # 碎石
        return {15.0: 4, 20.0: 5, 31.5: 6, 40.0: 7}.get(dmax, -1)
    return {10.0: 0, 20.0: 1, 31.5: 2, 40.0: 3}.get(dmax, -1)


def bs_col(agg, dmax):
    if agg == 1:   # 碎石
        return {15.0: 3, 20.0: 4, 40.0: 5}.get(dmax, -1)
    return {10.0: 0, 20.0: 1, 40.0: 2}.get(dmax, -1)


def slump_row(slump):
    for i, (a, b) in enumerate(SLUMP_ROWS):
        if a <= slump <= b:
            return i
    return 3 if slump > 70 else 0


def bs_interp(wb, col):
    if wb <= 0.40:
        return BS_LO[0][col], BS_HI[0][col]
    if wb >= 0.70:
        return BS_LO[3][col], BS_HI[3][col]
    r = int((wb - 0.40) / 0.10)
    t = (wb - 0.40 - r * 0.10) / 0.10
    lo = BS_LO[r][col] + (BS_LO[r+1][col] - BS_LO[r][col]) * t
    hi = BS_HI[r][col] + (BS_HI[r+1][col] - BS_HI[r][col]) * t
    return lo, hi


def round_int(x):
    return int(x + 0.5) if x >= 0 else int(x - 0.5)


def solve(params):
    """params 字典 -> 计算书数据字典。"""
    fcuk, sigma, fce_in, fceg, gc, agg, dmax, slump, mmin, bs_mode, bs_in, \
        method, mcp, rc, rs, rg, ftest = params
    steps = {}

    # Step01
    if sigma <= 0:
        sigma = sigma_auto(fcuk)
    fcu0 = fcuk + 1.645 * sigma
    steps["fcu0"] = (fcuk, sigma, fcu0)

    # Step02
    if fce_in > 0:
        fce = fce_in
        steps["fce"] = ("实测", fce, None)
    else:
        if gc <= 0:
            gc = gc_auto(fceg)
        fce = gc * fceg
        steps["fce"] = ("估算", fce, (gc, fceg))

    # Step03
    if agg == 1:
        aa, ab = 0.53, 0.20
    else:
        aa, ab = 0.49, 0.13
    wb = round(aa * fce / (fcu0 + aa * ab * fce), 2)
    steps["wb"] = (aa, ab, wb)

    # Step04
    col = water_col(agg, dmax)
    row = slump_row(slump)
    mw0 = WATER[row][col]
    steps["water"] = (row, col, mw0)

    # Step05
    mb0_cal = mw0 / wb
    mb0 = round_int(mb0_cal)
    if mmin > 0 and mb0 < mmin:
        steps["mb0"] = (mb0_cal, mmin, mmin)
        mb0 = mmin
    else:
        steps["mb0"] = (mb0_cal, mmin, mb0)

    # Step06
    if bs_mode == 2:
        bs = bs_in
        steps["bs"] = ("题给", bs_in, None, None)
    else:
        colb = bs_col(agg, dmax)
        lo, hi = bs_interp(wb, colb)
        bs = round_int((lo + hi) / 2.0)
        adj = 0
        if slump > 60:
            adj = int((slump - 60) / 20)
            bs += adj
        steps["bs"] = ("查表", bs, (lo, hi), adj)

    # Step07
    if method == 2:
        vagg = 1.0 - mb0 / rc - mw0 / 1000.0 - 0.01
        r = bs / (100.0 - bs)
        mg = round_int(vagg / (r / rs + 1.0 / rg))
        ms = round_int(mg * r)
        vsum = mb0 / rc + ms / rs + mg / rg + mw0 / 1000.0 + 0.01
        steps["sand"] = ("体积", rc, rs, rg, vagg, r, mg, ms, vsum)
    else:
        s = mcp - mb0 - mw0
        ms = round_int(s * bs / 100.0)
        mg = round_int(s - ms)
        steps["sand"] = ("质量", mcp, s, ms, mg)

    # Step08 汇总
    ms = steps["sand"][7] if method == 2 else steps["sand"][3]
    mg = steps["sand"][6] if method == 2 else steps["sand"][4]
    steps["sum"] = (mb0, ms, mg, mw0, wb, bs)

    # Step09 试配
    if ftest > 0:
        delta = ftest - fcu0
        if delta >= 3:
            dwb = 0.02
        elif delta >= 1:
            dwb = 0.01
        elif delta <= -3:
            dwb = -0.02
        elif delta <= -1:
            dwb = -0.01
        else:
            dwb = 0.0
        wb2 = round(wb + dwb, 2)
        mb02 = round_int(mw0 / wb2)
        steps["trymix"] = (ftest, delta, dwb, wb2, mb02, ms / mb02, mg / mb02)

    return steps


def esc(s):
    return str(s)


def render_md(params, steps, fname):
    fcuk, sigma, fce_in, fceg, gc, agg, dmax, slump, mmin, bs_mode, bs_in, \
        method, mcp, rc, rs, rg, ftest = params
    sigma_used = steps["fcu0"][1]
    now = datetime.datetime.now().strftime("%Y-%m-%d %H:%M")
    L = []
    L.append("# 混凝土初步配合比设计计算书")
    L.append("")
    L.append(f"生成时间：{now}   依据：JGJ 55（《混凝土配合比设计计算笔记》六步法）")
    L.append("")
    L.append("## 已知条件")
    L.append("")
    L.append("| 项目 | 取值 |")
    L.append("|---|---|")
    L.append(f"| 设计强度等级 | C{fcuk:g} |")
    L.append(f"| 强度标准差 σ | {sigma_used:g} MPa（{'查表4.24' if sigma <= 0 else '输入'}） |")
    if fce_in > 0:
        L.append(f"| 水泥实际强度 fce | {fce_in:g} MPa（实测） |")
    else:
        L.append(f"| 水泥等级 / γc | {fceg:g} MPa / {gc:g}（表4.25） |")
    L.append(f"| 粗骨料 | {'碎石' if agg == 1 else '卵石'}，最大粒径 {dmax:g} mm |")
    L.append(f"| 坍落度 | {slump:g} mm |")
    L.append(f"| 砂率 | {'题给' if bs_mode == 2 else '查表4.17'} |")
    L.append("")
    L.append("## Step01 配置强度")
    L.append("")
    L.append("$$f_{cu,0}=f_{cu,k}+1.645\\sigma$$")
    L.append("")
    fcuk_u, sigma_u, fcu0 = steps["fcu0"]
    L.append(f"fcu,0 = {fcuk_u:g} + 1.645×{sigma_u:g} = **{fcu0:.1f} MPa**")
    L.append("")
    L.append("## Step02 水泥实际强度")
    L.append("")
    mode_fce, fce, info = steps["fce"]
    if mode_fce == "实测":
        L.append(f"采用实测值：fce = **{fce:.1f} MPa**")
    else:
        gc_v, fceg_v = info
        L.append("$$f_{ce}=\\gamma_c\\cdot f_{ce,g}$$")
        L.append("")
        L.append(f"fce = {gc_v:g}×{fceg_v:g} = **{fce:.1f} MPa**")
    L.append("")
    L.append("## Step03 水胶比")
    L.append("")
    aa, ab, wb = steps["wb"]
    L.append("$$W/B=\\frac{\\alpha_a f_{ce}}{f_{cu,0}+\\alpha_a\\alpha_b f_{ce}}$$")
    L.append("")
    L.append(f"{'碎石' if agg == 1 else '卵石'}：αa={aa:g}，αb={ab:g}")
    L.append("")
    num = aa * fce
    den = fcu0 + aa * ab * fce
    L.append(f"分子 = {aa:g}×{fce:.1f} = {num:.3f}")
    L.append("")
    L.append(f"分母 = {fcu0:.1f} + {aa:g}×{ab:g}×{fce:.1f} = {den:.3f}")
    L.append("")
    L.append(f"W/B = {num:.3f}/{den:.3f} = **{wb:.2f}**（取两位小数）")
    L.append("")
    if wb < 0.40 or wb > 0.80:
        L.append("> 提示：W/B 超出 0.40~0.80，用水量需试验确定。")
        L.append("")
    L.append("## Step04 用水量（表4.16 查表）")
    L.append("")
    row, col, mw0 = steps["water"]
    L.append(f"坍落度 {slump:g} mm 属 {SLUMP_ROWS[row][0]}~{SLUMP_ROWS[row][1]} mm 档，"
             f"{'碎石' if agg == 1 else '卵石'} Dmax={dmax:g} mm，查表 4.16：")
    L.append("")
    L.append(f"**mw0 = {mw0:g} kg/m³**")
    L.append("")
    L.append("## Step05 胶凝材料用量")
    L.append("")
    L.append("$$m_{b0}=\\frac{m_{w0}}{W/B}$$")
    L.append("")
    mb0_cal, mmin, mb0 = steps["mb0"]
    L.append(f"mb0 = {mw0:g}/{wb:.2f} = {mb0_cal:.1f} → 取整数 {round_int(mb0_cal)} kg/m³")
    L.append("")
    if mmin > 0 and mb0 < mmin:
        L.append(f"与最小胶材 {mmin:g} 比较：计算值 < 规定值，**取 {mb0:g} kg/m³**")
    else:
        if mmin > 0:
            L.append(f"与最小胶材 {mmin:g} 比较：计算值 ≥ 规定值，取 {mb0:g} kg/m³")
        else:
            L.append(f"**mb0 = {mb0:g} kg/m³**")
    L.append("")
    L.append("## Step06 砂率")
    L.append("")
    bs_mode_v, bs, rng, adj = steps["bs"]
    if bs_mode_v == "题给":
        L.append(f"题目给定：**βs = {bs:g}%**")
    else:
        lo, hi = rng
        L.append(f"W/B={wb:.2f}、{'碎石' if agg == 1 else '卵石'} Dmax={dmax:g} mm，查表 4.17 得区间 {lo:.1f}%~{hi:.1f}%")
        L.append("")
        L.append(f"取中值：( {lo:.1f} + {hi:.1f} )/2 = {(lo+hi)/2:.1f}% → 取整")
        if adj:
            L.append("")
            L.append(f"坍落度 >60mm，每增大 20mm 加 1%：修正 +{adj}%")
        L.append("")
        L.append(f"**βs = {bs:g}%**")
    L.append("")
    L.append("## Step07 砂、石用量")
    L.append("")
    if method == 2:
        _, rc_, rs_, rg_, vagg, r, mg, ms, vsum = steps["sand"]
        L.append("**绝对体积法**（含气量 α=1% 固定）：")
        L.append("")
        L.append("$$\\frac{m_{c0}}{\\rho_c}+\\frac{m_{s0}}{\\rho_s}+\\frac{m_{g0}}{\\rho_g}+\\frac{m_{w0}}{\\rho_w}+0.01\\alpha=1$$")
        L.append("")
        L.append(f"骨料体积 Vagg = 1 − {mb0:g}/{rc_:g} − {mw0:g}/1000 − 0.01 = **{vagg:.4f}**")
        L.append("")
        L.append(f"砂率比 R = βs/(100−βs) = {bs:g}/{100-bs:g} = **{r:.4f}**")
        L.append("")
        L.append(f"mg = Vagg/(R/ρs+1/ρg) = {vagg:.4f}/({r:.4f}/{rs_:g}+1/{rg_:g}) = **{mg:g} kg/m³**")
        L.append("")
        L.append(f"ms = mg×R = {mg:g}×{r:.4f} = **{ms:g} kg/m³**")
        L.append("")
        L.append(f"体积复核：ΣV = {mb0:g}/{rc_:g} + {ms:g}/{rs_:g} + {mg:g}/{rg_:g} + {mw0:g}/1000 + 0.01 = **{vsum:.4f}** "
                 f"{'≈ 1，满足体积方程。' if abs(vsum-1) < 0.01 else '≠ 1，请核查。'}")
        L.append("")
        L.append(f"表观密度 ρ0 = C+S+G+W = {mb0:g}+{ms:g}+{mg:g}+{mw0:g} = **{mb0+ms+mg+mw0:g} kg/m³**")
    else:
        mcp_, s, ms, mg = steps["sand"][1:5]
        L.append("**质量法**（假定表观密度 mcp）：")
        L.append("")
        L.append(f"砂石合计 = mcp − mb0 − mw0 = {mcp_:g} − {mb0:g} − {mw0:g} = **{s:g} kg/m³**")
        L.append("")
        L.append(f"ms = Σ×βs% = {s:g}×{bs:g}% = **{ms:g} kg/m³**")
        L.append("")
        L.append(f"mg = Σ − ms = {s:g} − {ms:g} = **{mg:g} kg/m³**")
    L.append("")
    L.append("## Step08 初步配合比汇总")
    L.append("")
    mb0_, ms_, mg_, mw0_, wb_, bs_ = steps["sum"]
    L.append("| 材料 | 水泥 C | 砂 S | 石 G | 水 W | 合计 |")
    L.append("|---|---|---|---|---|---|")
    L.append(f"| 用量(kg/m³) | {mb0_} | {ms_} | {mg_} | {mw0_} | {mb0_+ms_+mg_+mw0_} |")
    L.append("")
    L.append(f"水胶比 W/B = {wb_:.2f}，砂率 βs = {bs_:g}%")
    L.append("")
    L.append(f"质量比 C:S:G = 1:{ms_/mb0_:.2f}:{mg_/mb0_:.2f}")
    L.append("")
    if "trymix" in steps:
        ft, delta, dwb, wb2, mb02, y2, z2 = steps["trymix"]
        L.append("## Step09 试配调整")
        L.append("")
        L.append(f"试配强度 ftest = {ft:g} MPa，Δ = ftest − fcu,0 = {delta:+.1f} MPa")
        L.append("")
        if dwb > 0:
            L.append(f"Δ≥{'+1 或 +3 档'}：W/B 增大 {dwb:.2f}")
        elif dwb < 0:
            L.append(f"Δ≤{'−1 或 −3 档'}：W/B 减小 {abs(dwb):.2f}")
        else:
            L.append("−1<Δ<1：W/B 不变")
        L.append("")
        L.append(f"新 W/B = {wb2:.2f}，新 C = {mw0_:g}/{wb2:.2f} = {mb02:g} kg/m³")
        L.append("")
        L.append(f"新 C:S:G = 1:{y2:.2f}:{z2:.2f}")
        L.append("")
    L.append("## 结论")
    L.append("")
    L.append(f"初步配合比：**C={mb0_}  S={ms_}  G={mg_}  W={mw0_}（kg/m³）**，"
             f"W/B={wb_:.2f}，βs={bs_:g}%。")
    L.append("")
    L.append("此为初步配合比，须经试拌调整坍落度、强度与耐久性试验后方可定稿。")
    L.append("")
    with open(fname + ".md", "w", encoding="utf-8") as f:
        f.write("\n".join(L))
    return L


def render_html(params, steps, fname):
    md_lines = render_md(params, steps, "mixratio_report")
    # 用最小 HTML 包装器（表格从 md 简易转换）
    now = datetime.datetime.now().strftime("%Y-%m-%d %H:%M")
    H = []
    H.append("<!DOCTYPE html><html lang='zh'><head><meta charset='utf-8'>")
    H.append("<title>混凝土配合比计算书</title><style>")
    H.append("body{font-family:'Microsoft YaHei',sans-serif;max-width:820px;margin:24px auto;padding:0 16px;color:#222;line-height:1.7}")
    H.append("h1{font-size:22px;border-bottom:2px solid #333;padding-bottom:8px}")
    H.append("h2{font-size:18px;margin-top:28px;border-left:4px solid #333;padding-left:8px}")
    H.append("table{border-collapse:collapse;margin:12px 0;width:100%}")
    H.append("th,td{border:1px solid #999;padding:6px 8px;text-align:center}")
    H.append("th{background:#eee}")
    H.append(".formula{background:#f6f6f6;border:1px solid #ddd;padding:10px 14px;margin:10px 0;font-size:16px}")
    H.append("b{color:#000}")
    H.append("@media print{body{margin:0}h2{page-break-after:avoid}}")
    H.append("</style></head><body>")
    in_table = False
    for line in md_lines:
        if line.startswith("| "):
            cells = [c.strip() for c in line.strip().strip("|").split("|")]
            if not in_table:
                H.append("<table>")
                in_table = True
            if all(c.startswith("-") for c in cells if c):
                continue
            tag = "th" if line.startswith("| 项目") or line.startswith("| 材料") else "td"
            H.append("<tr>" + "".join(f"<{tag}>{c}</{tag}>" for c in cells) + "</tr>")
        else:
            if in_table:
                H.append("</table>")
                in_table = False
            if line.startswith("# "):
                H.append("<h1>" + line[2:] + "</h1>")
            elif line.startswith("## "):
                H.append("<h2>" + line[3:] + "</h2>")
            elif line.startswith("$$"):
                H.append("<div class='formula'>" + line.strip("$") + "</div>")
            elif line.strip() == "":
                pass
            else:
                H.append("<p>" + line.replace("**", "<b>", 1).replace("**", "</b>", 1) + "</p>")
    if in_table:
        H.append("</table>")
    H.append("</body></html>")
    with open(fname + ".html", "w", encoding="utf-8") as f:
        f.write("\n".join(H))
    print(f"计算书已生成：{fname}.md / {fname}.html")


def main():
    argv = sys.argv[1:]
    if "--demo1" in argv:
        # 文档算例1：C30 碎石 20mm 质量法
        params = (30, 0, 0, 42.5, 1.16, 1, 20, 60, 280, 1, 0, 1,
                  2400, 3100, 2640, 2680, 0)
        steps = solve(params)
        render_html(params, steps, "mixratio_report")
        return
    if "--demo2" in argv:
        # 文档算例2：C30 框架柱 碎石 40mm 体积法
        params = (30, 4.8, 47.1, 0, 0, 1, 40, 40, 0, 2, 36, 2,
                  2400, 3100, 2640, 2680, 0)
        steps = solve(params)
        render_html(params, steps, "mixratio_report")
        return

    print("混凝土初步配合比设计 —— 计算书生成器")
    fcuk = float(input("设计强度等级值 fcu,k (如30): ").strip())
    sigma = float(input("标准差 σ (0=按表4.24自动): ").strip() or "0")
    fce_in = float(input("水泥28d实测强度 fce (0=按等级估算): ").strip() or "0")
    fceg = gc = 0.0
    if fce_in <= 0:
        fceg = float(input("水泥等级 fce,g (32.5/42.5/52.5): ").strip())
        gc = float(input("富余系数 γc (0=按表4.25自动): ").strip() or "0")
    agg = int(input("粗骨料 (1=碎石 2=卵石): ").strip() or "1")
    dmax = float(input("最大粒径 Dmax (mm): ").strip())
    slump = float(input("坍落度 (mm): ").strip())
    mmin = float(input("最小胶材用量 (0=跳过): ").strip() or "0")
    bs_mode = int(input("砂率 (1=查表4.17 2=题给): ").strip() or "1")
    bs_in = float(input("题给砂率 βs%: ").strip() or "0") if bs_mode == 2 else 0.0
    method = int(input("砂石用量方法 (1=质量法 2=体积法): ").strip() or "1")
    mcp = float(input("表观密度 mcp (0=2400): ").strip() or "2400")
    rc = rs = rg = 0.0
    if method == 2:
        rc = float(input("ρc 水泥密度: ").strip())
        rs = float(input("ρs 砂密度: ").strip())
        rg = float(input("ρg 石密度: ").strip())
    ftest = float(input("试配强度 ftest (0=跳过): ").strip() or "0")

    params = (fcuk, sigma, fce_in, fceg, gc, agg, dmax, slump, mmin,
              bs_mode, bs_in, method, mcp, rc, rs, rg, ftest)
    steps = solve(params)
    render_html(params, steps, "mixratio_report")


if __name__ == "__main__":
    main()
