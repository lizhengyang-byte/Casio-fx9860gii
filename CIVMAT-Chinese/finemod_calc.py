#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
finemod_calc.py —— 砂细度模数与级配评定 中文计算书生成器（PC 版）

方法严格依据《砂筛分试验例题详解：细度模数计算与级配评定》：
  1. 三种输入模式：筛余质量 m(g)+总量 M / 分计筛余 a% / 累计筛余 A%
  2. 总量校核：Σm 与 M 差率 ≤1% 合格
  3. 分计筛余 a% = m/M×100；累计筛余 A% = Σa；通过率 P% = 100-A%
  4. 细度模数 Mx = [(A2+A3+A4+A5+A6)-5A1]/(100-A1)
  5. 粗细分级（六档）：<0.7 超出 / 0.7~1.5 特细 / 1.6~2.2 细 /
     2.3~3.0 中 / 3.1~3.7 粗 / >3.7 特粗
  6. 三区级配评定（按累计筛余 A%）：4.75、0.60 两档超差即不合格；
     其余档超差之和 ≤5% 合格

用法：
  python finemod_calc.py                     # 交互输入
  python finemod_calc.py 500 5 100 150 145 80 20   # 例题：M m1..m6
  python finemod_calc.py --a 1 20 30 29 16 4        # 分计筛余模式
  python finemod_calc.py --A 1 21 51 80 96 100      # 累计筛余模式

输出：finemod_report.md / finemod_report.html（计算书，含筛分计算表）
纯标准库，双击即用。
"""

import sys
import datetime
import html as _html

SIEVE = ["4.75", "2.36", "1.18", "0.60", "0.30", "0.15"]

# 三区级配：累计筛余 A% 区间（JGJ52）
ZONES = [
    ("Ⅰ区", [0, 5, 35, 71, 80, 90],  [10, 35, 65, 85, 95, 100]),
    ("Ⅱ区", [0, 0, 10, 41, 70, 90],  [10, 25, 50, 70, 92, 100]),
    ("Ⅲ区", [0, 0,  0, 16, 55, 90],  [10, 15, 25, 40, 85, 100]),
]


def r1(x):
    """一位小数"""
    return f"{x:.1f}"


def r2(x):
    return f"{x:.2f}"


def grade(mx):
    if mx < 0.7:
        return "超出范围（不宜使用）"
    if mx <= 1.5:
        return "特细砂"
    if mx <= 2.2:
        return "细砂"
    if mx <= 3.0:
        return "中砂"
    if mx <= 3.7:
        return "粗砂"
    return "特粗砂"


def zone_check(A):
    """三区评定：返回 [(区名, 逐档判定, d1d4超差, Σd, 合格), ...]"""
    res = []
    for name, lo, hi in ZONES:
        d = []
        for i in range(6):
            if A[i] < lo[i]:
                d.append(lo[i] - A[i])
            elif A[i] > hi[i]:
                d.append(A[i] - hi[i])
            else:
                d.append(0.0)
        crit = d[0] > 0 or d[3] > 0          # 4.75 / 0.60 超差
        dsum = sum(d)
        ok = (not crit) and dsum <= 5.0
        res.append((name, d, crit, dsum, ok))
    return res


def fmt_zone(zo):
    name, d, crit, dsum, ok = zo
    if crit:
        verdict = "不合格（4.75mm 或 0.60mm 档超差）"
    else:
        verdict = "合格（超差总和 Σd=%.1f%% ≤5%%）" % dsum if ok \
                  else "不合格（超差总和 Σd=%.1f%% >5%%）" % dsum
    return name, d, verdict, ok


def report(mode, M, m, a, A, fname):
    """生成计算书（Markdown + HTML）。"""
    loss = abs(M - sum(m)) / M * 100.0 if mode == 1 else None
    num = A[1] + A[2] + A[3] + A[4] + A[5] - 5.0 * A[0]
    mx = num / (100.0 - A[0])
    cls = grade(mx)
    zones = zone_check(A)
    now = datetime.datetime.now().strftime("%Y-%m-%d %H:%M")

    # ---------- Markdown ----------
    L = []
    L.append("# 砂筛分试验计算书 —— 细度模数与级配评定")
    L.append("")
    L.append(f"生成时间：{now}   依据：GB/T 14684、JGJ 52（《砂筛分试验例题详解》方法）")
    L.append("")
    L.append("## Step01 已知条件与筛分数据")
    if mode == 1:
        L.append(f"砂样总量 M = {r1(M)} g，六档筛余质量：")
        L.append("")
        L.append("| 筛孔(mm) | 4.75 | 2.36 | 1.18 | 0.60 | 0.30 | 0.15 |")
        L.append("|---|---|---|---|---|---|---|")
        L.append("| 筛余 m(g) | " + " | ".join(r1(x) for x in m) + " |")
    elif mode == 2:
        L.append("输入模式：分计筛余 a%（%）")
    else:
        L.append("输入模式：累计筛余 A%（%）")
    L.append("")
    L.append("## Step02 筛分计算表")
    if mode == 1:
        L.append("分计筛余 a% = m/M×100；累计筛余 A% = Σa；通过率 P% = 100-A%")
    L.append("")
    L.append("| 筛孔(mm) | 分计筛余 a(%) | 累计筛余 A(%) | 通过率 P(%) |")
    L.append("|---|---|---|---|")
    for i in range(6):
        L.append(f"| {SIEVE[i]} | {r1(a[i])} | {r1(A[i])} | {r1(100 - A[i])} |")
    L.append("")
    if mode == 1:
        L.append("## Step03 筛分损失校核")
        L.append(f"Σm = {r1(sum(m))} g，损失率 L = |M-Σm|/M×100 = |{r1(M)}-{r1(sum(m))}|/{r1(M)}×100 = {r2(loss)}%")
        L.append("")
        L.append(f"**判定：{r2(loss)}% ≤ 1%，筛分损失合格，可以继续计算。**" if loss <= 1.0
                 else f"**判定：{r2(loss)}% > 1%，筛分损失超限，应重新筛分。**")
    else:
        L.append("## Step03 数据校核")
        L.append(f"Σa = {r1(A[5])}%，" + ("接近 100%，可以继续。" if abs(A[5] - 100) <= 5 else "偏差较大，请核查数据。"))
    L.append("")
    L.append("## Step04 细度模数计算")
    L.append("")
    L.append("$$M_x = \\frac{(A_{2.36}+A_{1.18}+A_{0.60}+A_{0.30}+A_{0.15})-5A_{4.75}}{100-A_{4.75}}$$")
    L.append("")
    L.append(f"代入：Mx = [({r1(A[1])}+{r1(A[2])}+{r1(A[3])}+{r1(A[4])}+{r1(A[5])}) - 5×{r1(A[0])}] / (100 - {r1(A[0])})")
    L.append("")
    L.append(f"分子 = {r1(A[1])}+{r1(A[2])}+{r1(A[3])}+{r1(A[4])}+{r1(A[5])} - {r1(5*A[0])} = {r1(num + 5*A[0])} - {r1(5*A[0])} = **{r1(num)}**")
    L.append("")
    L.append(f"分母 = 100 - {r1(A[0])} = **{r1(100 - A[0])}**")
    L.append("")
    L.append(f"**Mx = {r1(num)} / {r1(100 - A[0])} = {r2(mx)}**")
    L.append("")
    L.append("## Step05 粗细分级判定")
    L.append("")
    L.append(f"Mx = {r2(mx)}，对照 JGJ 52 分级表：**{cls}**。")
    L.append("")
    L.append("## Step06 三区级配评定（按累计筛余 A%）")
    L.append("")
    for name, d, verdict, ok in (fmt_zone(z) for z in zones):
        L.append(f"### {name}")
        L.append("")
        L.append("| 筛孔(mm) | 累计A(%) | 区间 | 超差(%) | 判定 |")
        L.append("|---|---|---|---|---|")
        for i in range(6):
            zname, _, _ = name, None, None
            lo, hi = ZONES[[z[0] for z in ZONES].index(name)][1][i], \
                     ZONES[[z[0] for z in ZONES].index(name)][2][i]
            L.append(f"| {SIEVE[i]} | {r1(A[i])} | {lo}~{hi} | "
                     f"{r1(d[i]) if d[i] else '0'} | "
                     f"{'区内' if not d[i] else '超差'} |")
        L.append("")
        L.append(f"**{name}：{verdict}。**")
        L.append("")
    ok_names = [name for name, _, _, ok in (fmt_zone(z) for z in zones) if ok]
    L.append("## Step07 结论")
    L.append("")
    if ok_names:
        L.append(f"细度模数 Mx = **{r2(mx)}**，分级为**{cls}**；级配落入 **{'、'.join(ok_names)}**，级配合格。")
    else:
        L.append(f"细度模数 Mx = **{r2(mx)}**，分级为**{cls}**；三区均不合格，应调整级配或重新筛分。")
    L.append("")
    md = "\n".join(L)

    # ---------- HTML ----------
    H = []
    H.append("<!DOCTYPE html><html lang='zh'><head><meta charset='utf-8'>")
    H.append("<title>砂筛分试验计算书</title><style>")
    H.append("body{font-family:'Microsoft YaHei',sans-serif;max-width:800px;margin:24px auto;padding:0 16px;color:#222;line-height:1.7}")
    H.append("h1{font-size:22px;border-bottom:2px solid #333;padding-bottom:8px}")
    H.append("h2{font-size:18px;margin-top:28px;border-left:4px solid #333;padding-left:8px}")
    H.append("h3{font-size:16px}")
    H.append("table{border-collapse:collapse;margin:12px 0;width:100%}")
    H.append("th,td{border:1px solid #999;padding:6px 8px;text-align:center}")
    H.append("th{background:#eee}")
    H.append(".ok{color:#0a6d0a;font-weight:bold}")
    H.append(".bad{color:#b00;font-weight:bold}")
    H.append(".formula{background:#f6f6f6;border:1px solid #ddd;padding:10px 14px;margin:10px 0;font-size:16px}")
    H.append("@media print{body{margin:0}h2{page-break-after:avoid}}")
    H.append("</style></head><body>")
    H.append("<h1>砂筛分试验计算书</h1>")
    H.append(f"<p>生成时间：{now}　依据：GB/T 14684、JGJ 52（砂筛分试验例题详解方法）</p>")
    H.append("<h2>Step01 已知条件与筛分数据</h2>")
    if mode == 1:
        H.append(f"<p>砂样总量 M = <b>{r1(M)} g</b>，六档筛余质量：</p>")
        H.append("<table><tr><th>筛孔(mm)</th>" +
                 "".join(f"<th>{s}</th>" for s in SIEVE) + "</tr>")
        H.append("<tr><td>筛余 m(g)</td>" +
                 "".join(f"<td>{r1(x)}</td>" for x in m) + "</tr></table>")
    else:
        H.append(f"<p>输入模式：{'分计筛余 a%' if mode == 2 else '累计筛余 A%'}（%）</p>")
    H.append("<h2>Step02 筛分计算表</h2>")
    if mode == 1:
        H.append("<p>分计筛余 a% = m/M×100；累计筛余 A% = Σa；通过率 P% = 100-A%</p>")
    H.append("<table><tr><th>筛孔(mm)</th><th>分计筛余 a(%)</th><th>累计筛余 A(%)</th><th>通过率 P(%)</th></tr>")
    for i in range(6):
        H.append(f"<tr><td>{SIEVE[i]}</td><td>{r1(a[i])}</td><td>{r1(A[i])}</td><td>{r1(100-A[i])}</td></tr>")
    H.append("</table>")
    H.append("<h2>Step03 校核</h2>")
    if mode == 1:
        ok_loss = loss <= 1.0
        H.append(f"<p>Σm = {r1(sum(m))} g，损失率 L = |M-Σm|/M×100 = "
                 f"{r2(loss)}%</p>")
        H.append(f"<p class='{'ok' if ok_loss else 'bad'}'>判定：{r2(loss)}% "
                 f"{'≤ 1%，筛分损失合格。' if ok_loss else '> 1%，超限，应重新筛分。'}</p>")
    else:
        H.append(f"<p>Σa = {r1(A[5])}%，" +
                 ("接近 100%，可以继续。</p>" if abs(A[5]-100) <= 5 else "偏差较大，请核查数据。</p>"))
    H.append("<h2>Step04 细度模数计算</h2>")
    H.append("<div class='formula'>Mx = [(A<sub>2.36</sub>+A<sub>1.18</sub>+A<sub>0.60</sub>+A<sub>0.30</sub>+A<sub>0.15</sub>) − 5A<sub>4.75</sub>] / (100 − A<sub>4.75</sub>)</div>")
    H.append(f"<p>代入：Mx = [({r1(A[1])}+{r1(A[2])}+{r1(A[3])}+{r1(A[4])}+{r1(A[5])}) − 5×{r1(A[0])}] ÷ (100 − {r1(A[0])})</p>")
    H.append(f"<p>分子 = {r1(A[1])}+{r1(A[2])}+{r1(A[3])}+{r1(A[4])}+{r1(A[5])} − {r1(5*A[0])} = {r1(num+5*A[0])} − {r1(5*A[0])} = <b>{r1(num)}</b></p>")
    H.append(f"<p>分母 = 100 − {r1(A[0])} = <b>{r1(100-A[0])}</b></p>")
    H.append(f"<p style='font-size:18px'><b>Mx = {r1(num)} ÷ {r1(100-A[0])} = {r2(mx)}</b></p>")
    H.append("<h2>Step05 粗细分级判定</h2>")
    H.append(f"<p>Mx = {r2(mx)} → <b>{cls}</b>（分级表：&lt;0.7 超出范围 / 0.7~1.5 特细砂 / 1.6~2.2 细砂 / 2.3~3.0 中砂 / 3.1~3.7 粗砂 / &gt;3.7 特粗砂）</p>")
    H.append("<h2>Step06 三区级配评定（按累计筛余 A%）</h2>")
    for z in zones:
        name, d, verdict, ok = fmt_zone(z)
        idx = [zz[0] for zz in ZONES].index(name)
        H.append(f"<h3>{name}</h3><table><tr><th>筛孔(mm)</th><th>累计A(%)</th><th>区间</th><th>超差(%)</th><th>判定</th></tr>")
        for i in range(6):
            cls_td = "ok" if not d[i] else "bad"
            H.append(f"<tr><td>{SIEVE[i]}</td><td>{r1(A[i])}</td>"
                     f"<td>{ZONES[idx][1][i]}~{ZONES[idx][2][i]}</td>"
                     f"<td>{r1(d[i]) if d[i] else '0'}</td>"
                     f"<td class='{cls_td}'>{'区内' if not d[i] else '超差'}</td></tr>")
        H.append("</table>")
        H.append(f"<p class='{'ok' if ok else 'bad'}'><b>{name}：{verdict}</b></p>")
    H.append("<h2>Step07 结论</h2>")
    if ok_names:
        H.append(f"<p class='ok'>细度模数 Mx = {r2(mx)}，{cls}；级配落入 "
                 f"{'、'.join(ok_names)}，级配合格。</p>")
    else:
        H.append(f"<p class='bad'>细度模数 Mx = {r2(mx)}，{cls}；三区均不合格。</p>")
    H.append("</body></html>")
    html_text = "\n".join(H)

    with open(fname + ".md", "w", encoding="utf-8") as f:
        f.write(md)
    with open(fname + ".html", "w", encoding="utf-8") as f:
        f.write(html_text)
    print(f"计算书已生成：{fname}.md / {fname}.html")


def parse_args(argv):
    if len(argv) >= 2 and argv[0] == "--a":
        a = [float(x) for x in argv[1:7]]
        A = []
        cum = 0.0
        for x in a:
            cum += x
            A.append(cum)
        return 2, 0.0, [], a, A
    if len(argv) >= 2 and argv[0] == "--A":
        A = [float(x) for x in argv[1:7]]
        a = [A[i] - (A[i-1] if i else 0.0) for i in range(6)]
        return 3, 0.0, [], a, A
    if len(argv) >= 7:
        M = float(argv[0])
        m = [float(x) for x in argv[1:7]]
        a = [x / M * 100.0 for x in m]
        A = []
        cum = 0.0
        for x in a:
            cum += x
            A.append(cum)
        return 1, M, m, a, A
    return None


def interactive():
    print("砂细度模数与级配评定 —— 计算书生成器")
    print("输入模式：1=筛余质量(g)  2=分计筛余a%  3=累计筛余A%")
    mode = int(input("模式: ").strip() or "1")
    if mode == 1:
        M = float(input("砂样总量 M(g): ").strip())
        m = []
        for s in SIEVE:
            m.append(float(input(f"{s}mm 筛余 m(g): ").strip()))
        a = [x / M * 100.0 for x in m]
        A = []
        cum = 0.0
        for x in a:
            cum += x
            A.append(cum)
    elif mode == 2:
        M, m = 0.0, []
        a = []
        for s in SIEVE:
            a.append(float(input(f"{s}mm 分计筛余 a(%): ").strip()))
        A = []
        cum = 0.0
        for x in a:
            cum += x
            A.append(cum)
    else:
        M, m, a = 0.0, [], []
        A = [float(input(f"{s}mm 累计筛余 A(%): ").strip()) for s in SIEVE]
        a = [A[i] - (A[i-1] if i else 0.0) for i in range(6)]
    return mode, M, m, a, A


def main():
    argv = sys.argv[1:]
    got = parse_args(argv)
    if got:
        mode, M, m, a, A = got
    else:
        mode, M, m, a, A = interactive()
    report(mode, M, m, a, A, "finemod_report")


if __name__ == "__main__":
    main()
