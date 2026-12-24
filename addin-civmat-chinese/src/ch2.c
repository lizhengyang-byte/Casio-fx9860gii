/* 混凝土配合比设计与施工换算（mixratio/sitemix/volume）—— 中英双语版
 * mixratio：JGJ55 六步法 + 施工含水换算 + 每 50kg 水泥用量。 */
#include <math.h>
#include "ui.h"
#include "programs.h"

/* 表4.16 塑性混凝土用水量（kg/m3）：
 * 行=坍落度档 10-30/35-50/55-70/75-90
 * 列=卵石10,20,31.5,40 | 碎石15,20,31.5,40 */
static const double water[4][8] = {
    { 190, 170, 160, 150, 205, 185, 175, 165 },
    { 200, 180, 170, 160, 215, 195, 185, 175 },
    { 210, 190, 180, 170, 225, 205, 195, 185 },
    { 215, 195, 185, 175, 235, 215, 205, 195 },
};

/* 表4.17 砂率选用表（%）：
 * 行=W/B 0.40/0.50/0.60/0.70
 * 列=卵石10,20,40 | 碎石15,20,40 */
static const double bs_lo[4][6] = {
    { 26, 25, 24, 30, 29, 27 },
    { 30, 29, 28, 33, 32, 30 },
    { 33, 32, 31, 36, 35, 33 },
    { 36, 35, 34, 39, 38, 36 },
};
static const double bs_hi[4][6] = {
    { 32, 31, 30, 35, 34, 32 },
    { 35, 34, 33, 38, 37, 35 },
    { 38, 37, 36, 41, 40, 38 },
    { 41, 40, 39, 44, 43, 41 },
};

static double sigma_auto(double fcuk)
{
    if (fcuk <= 20.0) return 4.0;
    if (fcuk <= 45.0) return 5.0;
    return 6.0;
}

static double gc_auto(double fceg)
{
    if (fceg == 32.5) return 1.12;
    if (fceg == 42.5) return 1.16;
    if (fceg == 52.5) return 1.10;
    return 0.0;
}

/* 2. 混凝土配合比设计（JGJ 55 六步法） */
void mixratio(void)
{
    for (;;) {
        double fcuk, sigma, fcu0, fce, aa, ab, wb;
        double dmax, slump, mw0, mb0, bs, ms, mg;
        int agg = 0;

        if (!input_number(L("设计强度fcu,k MPa", "fcu,k MPa"), &fcuk)) return;
        report_begin();
        report_add(L("混凝土配合比设计", "Concrete Mix Design"));

        /* Step01 配置强度 */
        if (fcuk >= 60.0) {
            fcu0 = 1.15 * fcuk;
            report_add(L("Step01 fcu,0=1.15*fcu,k", "Step01 fcu0=1.15*fcu,k"));
            report_add(L("=1.15*%.0f=%.1f", "=1.15*%.0f=%.1f"), fcuk, fcu0);
        } else {
            if (!input_number(L("σ 0=查表4.24", "sigma (0=auto)"), &sigma)) return;
            if (sigma <= 0.0) sigma = sigma_auto(fcuk);
            fcu0 = fcuk + 1.645 * sigma;
            report_add(L("Step01 fcu,0=fcu,k+1.645σ", "Step01 fcu0=fcu,k+1.645*sigma"));
            report_add(L("=%.1f+1.645*%.1f=%.1f", "=%.1f+1.645*%.1f=%.1f"),
                       fcuk, sigma, fcu0);
        }

        /* Step02 水泥实际强度 */
        {
            double t;
            if (!input_number(L("fce实测 0=估算", "fce MPa (0=auto)"), &t)) return;
            fce = t;
        }
        if (fce <= 0.0) {
            double fceg, gc;
            if (!input_number(L("水泥等级fce,g", "fce,g MPa"), &fceg)) return;
            gc = gc_auto(fceg);
            if (gc <= 0.0) {
                if (!input_number(L("γc手动输入", "gamma_c manual"), &gc)) return;
            }
            fce = gc * fceg;
            report_add(L("Step02 fce=γc*fce,g", "Step02 fce=gc*fce,g"));
            report_add(L("=%.2f*%.0f=%.1f", "=%.2f*%.0f=%.1f"), gc, fceg, fce);
        } else {
            report_add(L("Step02 fce=%.1f 实测值", "Step02 fce=%.1f measured"), fce);
        }

        /* Step03 水胶比 */
        {
            double t;
            if (!input_number(L("骨料 1=碎 2=卵", "agg 1=crushed 2=pebble"), &t)) return;
            agg = (t >= 2.0) ? 2 : 1;
        }
        if (agg == 1) { aa = 0.53; ab = 0.20; }
        else          { aa = 0.49; ab = 0.13; }
        wb = aa * fce / (fcu0 + aa * ab * fce);
        wb = (double)(int)(wb * 100.0 + 0.5) / 100.0;
        report_add(L("Step03 %s αa=%.2f αb=%.2f",
                     "Step03 %s aa=%.2f ab=%.2f"),
                   agg == 1 ? L("碎石", "crushed") : L("卵石", "pebble"), aa, ab);
        report_add(L("W/B=αa*fce/(fcu0+αa*αb*fce)",
                     "W/B=aa*fce/(fcu0+aa*ab*fce)"));
        report_add(L("=%.2f*%.1f/(%.1f+%.2f)", "=%.2f*%.1f/(%.1f+%.2f)"),
                   aa, fce, fcu0, aa * ab * fce);
        report_add(L("W/B=%.2f", "W/B=%.2f"), wb);
        if (wb < 0.40 || wb > 0.80)
            report_add(L("W/B 超出0.40-0.80 试验确定", "W/B out of 0.40-0.80"));

        /* Step04 用水量（表4.16） */
        if (!input_number(L("粗骨料Dmax(mm)", "Dmax (mm)"), &dmax)) return;
        if (!input_number(L("坍落度(mm)", "slump (mm)"), &slump)) return;
        {
            int col = -1, row = 0;
            if (slump > 70.0)      row = 3;
            else if (slump > 50.0) row = 2;
            else if (slump > 30.0) row = 1;
            if (agg == 1) {
                if (dmax == 15.0) col = 4;
                else if (dmax == 20.0) col = 5;
                else if (dmax == 31.5) col = 6;
                else if (dmax == 40.0) col = 7;
            } else {
                if (dmax == 10.0) col = 0;
                else if (dmax == 20.0) col = 1;
                else if (dmax == 31.5) col = 2;
                else if (dmax == 40.0) col = 3;
            }
            if (col < 0) {
                report_add(L("Dmax 不在表4.16:", "Dmax not in table 4.16:"));
                report_add(L("卵石10/20/31.5/40", "pebble 10/20/31.5/40"));
                report_add(L("碎石15/20/31.5/40", "crushed 15/20/31.5/40"));
                if (!report_show()) return;
                continue;
            }
            mw0 = water[row][col];
            report_add(L("Step04 表4.16 查用水量", "Step04 water table 4.16"));
            report_add(L("坍落度%.0f档 Dmax=%.0f", "slump class %.0f Dmax=%.0f"),
                       slump, dmax);
            report_add(L("mw0=%.0f kg/m3", "mw0=%.0f kg/m3"), mw0);
        }

        /* Step05 胶材用量 */
        mb0 = mw0 / wb;
        mb0 = (double)(int)(mb0 + 0.5);
        {
            double mmin;
            if (!input_number(L("最小胶材 0=跳过", "min cement (0=skip)"), &mmin)) return;
            if (mmin > 0.0 && mb0 < mmin) {
                report_add(L("Step05 mb0=%.0f/%.2f=%.0f", "Step05 mb0=%.0f/%.2f=%.0f"),
                           mw0, wb, mw0 / wb);
                report_add(L("mb0<最小胶材%.0f 取大值", "mb0<min %.0f use min"), mmin);
                mb0 = mmin;
            } else {
                report_add(L("Step05 mb0=mw0/(W/B)", "Step05 mb0=mw0/(W/B)"));
                report_add(L("=%.0f/%.2f=%.0f", "=%.0f/%.2f=%.0f"), mw0, wb, mb0);
            }
        }

        /* Step06 砂率 */
        {
            double mode;
            if (!input_number(L("砂率 1=表4.17 2=题给", "BS 1=table 2=given"), &mode)) return;
            if (mode >= 2.0) {
                if (!input_number(L("题给砂率βs%", "given BS %"), &bs)) return;
                report_add(L("Step06 βs=%.0f%% 题给", "Step06 BS=%.0f%% given"), bs);
            } else {
                int col = -1;
                if (agg == 1) {
                    if (dmax == 15.0) col = 3;
                    else if (dmax == 20.0) col = 4;
                    else if (dmax == 40.0) col = 5;
                } else {
                    if (dmax == 10.0) col = 0;
                    else if (dmax == 20.0) col = 1;
                    else if (dmax == 40.0) col = 2;
                }
                if (col < 0) {
                    report_add(L("Dmax 无表4.17列 请题给", "Dmax no col, use given"));
                    if (!report_show()) return;
                    continue;
                }
                double lo, hi;
                if (wb <= 0.40) { lo = bs_lo[0][col]; hi = bs_hi[0][col]; }
                else if (wb >= 0.70) { lo = bs_lo[3][col]; hi = bs_hi[3][col]; }
                else {
                    int r = (int)((wb - 0.40) / 0.10);
                    double t = (wb - 0.40 - r * 0.10) / 0.10;
                    lo = bs_lo[r][col] + (bs_lo[r + 1][col] - bs_lo[r][col]) * t;
                    hi = bs_hi[r][col] + (bs_hi[r + 1][col] - bs_hi[r][col]) * t;
                }
                bs = (double)(int)((lo + hi) / 2.0 + 0.5);
                report_add(L("Step06 表4.17 W/B=%.2f", "Step06 table 4.17 W/B=%.2f"), wb);
                report_add(L("区间%.1f~%.1f 取中值", "range %.1f~%.1f mid"), lo, hi);
                if (slump > 60.0) {
                    int n = (int)((slump - 60.0) / 20.0);
                    bs += (double)n;
                    report_add(L("坍落度>60 修正+%.0f%%", "slump>60 adj +%.0f%%"), (double)n);
                }
                report_add(L("βs=%.0f%%", "BS=%.0f%%"), bs);
            }
        }

        /* Step07 砂石用量 */
        {
            double method;
            if (!input_number(L("1=质量法 2=体积法", "1=mass 2=volume"), &method)) return;
            if (method >= 2.0) {
                double rc, rs, rg;
                if (!input_number(L("ρc水泥密度", "Rc kg/m3"), &rc)) return;
                if (!input_number(L("ρs砂密度", "Rs kg/m3"), &rs)) return;
                if (!input_number(L("ρg石密度", "Rg kg/m3"), &rg)) return;
                double vagg = 1.0 - mb0 / rc - mw0 / 1000.0 - 0.01;
                double r = bs / (100.0 - bs);
                mg = vagg / (r / rs + 1.0 / rg);
                mg = (double)(int)(mg + 0.5);
                ms = (double)(int)(mg * r + 0.5);
                double vsum = mb0 / rc + ms / rs + mg / rg
                            + mw0 / 1000.0 + 0.01;
                report_add(L("Step07 绝对体积法 α=1%%", "Step07 volume method air=1%%"));
                report_add(L("Vagg=1-mb0/ρc-mw0/ρw-0.01", "Vagg=1-C/Rc-W/1000-0.01"));
                report_add(L("=%.4f", "=%.4f"), vagg);
                report_add(L("R=βs/(100-βs)=%.4f", "R=BS/(100-BS)=%.4f"), r);
                report_add(L("mg=Vagg/(R/ρs+1/ρg)", "MG=Vagg/(R/Rs+1/Rg)"));
                report_add(L("=%.0f kg", "=%.0f kg"), mg);
                report_add(L("ms=mg*R=%.0f kg", "MS=MG*R=%.0f kg"), ms);
                report_add(L("ΣV=%.4f %s", "Vsum=%.4f %s"), vsum,
                           fabs(vsum - 1.0) < 0.01 ? L("≈1 OK", "V=1 OK")
                                                    : L("复核!", "CHECK!"));
                report_add(L("ρ0=C+S+G+W=%.0f", "rho0=C+S+G+W=%.0f"),
                           mb0 + ms + mg + mw0);
            } else {
                double mcp;
                if (!input_number(L("mcp表观 0=2400", "mcp (0=2400)"), &mcp)) return;
                if (mcp <= 0.0) mcp = 2400.0;
                double sum = mcp - mb0 - mw0;
                ms = (double)(int)(sum * bs / 100.0 + 0.5);
                mg = (double)(int)(sum - ms + 0.5);
                report_add(L("Step07 质量法", "Step07 mass method"));
                report_add(L("ms+mg=mcp-mb0-mw0", "ms+mg=mcp-mb0-mw0"));
                report_add(L("=%.0f kg", "=%.0f kg"), sum);
                report_add(L("ms=Σ*βs%%=%.0f kg", "ms=sum*BS/100=%.0f kg"), ms);
                report_add(L("mg=Σ-ms=%.0f kg", "mg=sum-ms=%.0f kg"), mg);
            }
        }

        /* Step08 汇总 */
        report_add(L("Step08 初步配合比(kg/m3)", "Step08 mix table kg/m3"));
        report_add(L("C=%.0f S=%.0f G=%.0f W=%.0f", "C=%.0f S=%.0f G=%.0f W=%.0f"),
                   mb0, ms, mg, mw0);
        report_add(L("W/B=%.2f βs=%.0f%% Σ=%.0f", "W/B=%.2f BS=%.0f%% SUM=%.0f"),
                   wb, bs, mb0 + ms + mg + mw0);
        report_add(L("C:S:G=1:%.2f:%.2f", "C:S:G=1:%.2f:%.2f"), ms / mb0, mg / mb0);

        /* Step09 试配调整（可选） */
        {
            double ft;
            if (!input_number(L("ftest 0=跳过", "ftest MPa (0=skip)"), &ft)) return;
            if (ft > 0.0) {
                double delta = ft - fcu0;
                report_add(L("Step09 试配调整", "Step09 try mix adjust"));
                report_add(L("Δ=f试-f配=%.1f", "delta=ftest-fcu0=%.1f"), delta);
                if (delta >= 3.0)       { wb += 0.02; report_add(L("Δ≥3 W/B+0.02", "delta>=3 W/B+0.02")); }
                else if (delta >= 1.0)  { wb += 0.01; report_add(L("1≤Δ<3 W/B+0.01", "1<=delta<3 W/B+0.01")); }
                else if (delta <= -3.0) { wb -= 0.02; report_add(L("Δ≤-3 W/B-0.02", "delta<=-3 W/B-0.02")); }
                else if (delta <= -1.0) { wb -= 0.01; report_add(L("-3<Δ≤-1 W/B-0.01", "-3<delta<=-1 W/B-0.01")); }
                else                     report_add(L("-1<Δ<1 W/B不变", "-1<delta<1 no change"));
                wb = (double)(int)(wb * 100.0 + 0.5) / 100.0;
                mb0 = (double)(int)(mw0 / wb + 0.5);
                report_add(L("新W/B=%.2f C=%.0f", "new W/B=%.2f C=%.0f"), wb, mb0);
                report_add(L("新1:x:y=1:%.2f:%.2f", "new C:S:G=1:%.2f:%.2f"),
                           ms / mb0, mg / mb0);
            }
        }

        /* Step10 施工含水换算（可选） */
        {
            double t;
            if (!input_number(L("施工含水 1=是 0=否", "site moisture 1=yes 0=no"), &t)) return;
            if (t >= 1.0) {
                double sw, gw;
                if (!input_number(L("砂含水率ws%", "sand water %"), &sw)) return;
                if (!input_number(L("石含水率wg%", "stone water %"), &gw)) return;
                double swet = ms * (1.0 + sw / 100.0);
                double gwet = mg * (1.0 + gw / 100.0);
                double wadd = mw0 - ms * sw / 100.0 - mg * gw / 100.0;
                report_add(L("Step10 施工含水换算", "Step10 site mix"));
                report_add(L("S'=S(1+ws)=%.1f", "S'=S(1+ws)=%.1f"), swet);
                report_add(L("G'=G(1+wg)=%.1f", "G'=G(1+wg)=%.1f"), gwet);
                report_add(L("W'=W-S*ws-G*wg=%.1f", "W'=W-S*ws-G*wg=%.1f"), wadd);
                report_add(L("现场: C=%.0f S'=%.1f", "SITE: C=%.0f S'=%.1f"), mb0, swet);
                report_add(L("G'=%.1f W'=%.1f", "G'=%.1f W'=%.1f"), gwet, wadd);
            }
        }

        /* Step11 每 50kg 水泥用量 */
        {
            double y = ms / mb0, z = mg / mb0;
            report_add(L("Step11 每50kg水泥用量", "Step11 per 50kg cement"));
            report_add(L("C=50 S=%.0f G=%.0f W=%.0f", "C=50 S=%.0f G=%.0f W=%.0f"),
                       50.0 * y, 50.0 * z, 50.0 * wb);
        }

        report_add(L("结论: W/B=%.2f βs=%.0f%%", "Result: W/B=%.2f BS=%.0f%%"), wb, bs);
        report_add(L("为初步配合比 须试拌定稿", "preliminary, trial mix to confirm"));

        if (!report_show()) return;
    }
}

/* 7. 施工配合比换算（实验室 -> 现场湿料） */
void sitemix(void)
{
    for (;;) {
        double c, s, g, w, sw, gw;
        if (!input_number(L("C水泥kg/m3", "C kg/m3"), &c)) return;
        if (!input_number(L("S砂kg/m3", "S kg/m3"), &s)) return;
        if (!input_number(L("G石kg/m3", "G kg/m3"), &g)) return;
        if (!input_number(L("W水kg/m3", "W kg/m3"), &w)) return;
        if (!input_number(L("砂含水率ws%", "sand water %"), &sw)) return;
        if (!input_number(L("石含水率wg%", "stone water %"), &gw)) return;

        double swet = s * (1.0 + sw / 100.0);
        double gwet = g * (1.0 + gw / 100.0);
        double wadd = w - s * sw / 100.0 - g * gw / 100.0;

        report_begin();
        report_add(L("施工配合比换算", "Site Mix Correction"));
        report_add(L("已知: C=%.0f S=%.0f", "Given: C=%.0f S=%.0f"), c, s);
        report_add(L("G=%.0f W=%.0f", "G=%.0f W=%.0f"), g, w);
        report_add(L("ws=%.1f%% wg=%.1f%%", "ws=%.1f%% wg=%.1f%%"), sw, gw);
        report_add(L("Step01 S'=S(1+ws)", "Step01 S'=S(1+ws)"));
        report_add(L("=%.0f(1+%.3f)=%.1f", "=%.0f(1+%.3f)=%.1f"), s, sw / 100.0, swet);
        report_add(L("Step02 G'=G(1+wg)", "Step02 G'=G(1+wg)"));
        report_add(L("=%.0f(1+%.3f)=%.1f", "=%.0f(1+%.3f)=%.1f"), g, gw / 100.0, gwet);
        report_add(L("Step03 W'=W-S*ws-G*wg", "Step03 W'=W-S*ws-G*wg"));
        report_add(L("=%.0f-%.1f-%.1f", "=%.0f-%.1f-%.1f"), w, s * sw / 100.0, g * gw / 100.0);
        report_add(L("W'=%.1f", "W'=%.1f"), wadd);
        report_add(L("汇总: C=%.0f S'=%.1f", "TABLE: C=%.0f S'=%.1f"), c, swet);
        report_add(L("G'=%.1f W'=%.1f", "G'=%.1f W'=%.1f"), gwet, wadd);

        {
            double cb;
            if (!input_number(L("每盘水泥 0=跳过", "C per batch (0=skip)"), &cb)) return;
            if (cb > 0.0) {
                double k = cb / c;
                report_add(L("Step04 系数k=Cb/C=%.3f", "Step04 k=Cb/C=%.3f"), k);
                report_add(L("S=%.1f G=%.1f W=%.1f", "S=%.1f G=%.1f W=%.1f"),
                           swet * k, gwet * k, wadd * k);
            }
        }
        report_add(L("结论: W'=%.1f kg/m3", "Result: W'=%.1f kg/m3"), wadd);

        if (!report_show()) return;
    }
}

/* 16. 体积法校核（配合比体积复核） */
void volume(void)
{
    for (;;) {
        double mc, rc, ms, rs, mg, rg, mw, va;
        if (!input_number(L("Mc水泥kg", "Mc kg"), &mc)) return;
        if (!input_number(L("ρc kg/m3", "Rc kg/m3"), &rc)) return;
        if (!input_number(L("Ms砂kg", "Ms kg"), &ms)) return;
        if (!input_number(L("ρs kg/m3", "Rs kg/m3"), &rs)) return;
        if (!input_number(L("Mg石kg", "Mg kg"), &mg)) return;
        if (!input_number(L("ρg kg/m3", "Rg kg/m3"), &rg)) return;
        if (!input_number(L("Mw水kg", "Mw kg"), &mw)) return;
        if (!input_number(L("含气% 0=1", "air % (0=1)"), &va)) return;
        if (va <= 0.0) va = 1.0;

        double v = mc / rc + ms / rs + mg / rg + mw / 1000.0 + va / 100.0;
        double sum = mc + ms + mg + mw;
        double rho0 = sum / (1.0 - va / 100.0);

        report_begin();
        report_add(L("体积法校核", "Volume Method"));
        report_add(L("已知: Mc=%.0f Ms=%.0f", "Given: Mc=%.0f Ms=%.0f"), mc, ms);
        report_add(L("Mg=%.0f Mw=%.0f", "Mg=%.0f Mw=%.0f"), mg, mw);
        report_add(L("Step01 V=Mc/ρc+Ms/ρs", "Step01 V=Mc/Rc+Ms/Rs+"));
        report_add(L("+Mg/ρg+Mw/1000+α/100", "Mg/Rg+Mw/1000+air/100"));
        report_add(L("V=%.4f", "V=%.4f"), v);
        report_add(fabs(v - 1.0) < 0.005 ? L("V≈1 校核通过", "V~1 OK")
                                        : L("V≠1 需调整", "V!=1 check"));
        report_add(L("Step02 ρ0=Σ/(1-α)", "Step02 rho0=SUM/(1-air)"));
        report_add(L("=%.0f/%.2f=%.1f", "=%.0f/%.2f=%.1f"), sum, 1.0 - va / 100.0, rho0);
        report_add(L("结论: V=%.4f ρ0=%.1f", "Result: V=%.4f rho0=%.1f"), v, rho0);

        if (!report_show()) return;
    }
}
