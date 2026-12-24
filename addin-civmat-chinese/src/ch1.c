/* 骨料与基本材料性质（finemod/matprop/aggrade）—— 中英双语版
 * finemod：三输入模式、损失校核、Mx、六档分级、三区级配、平行试验。 */
#include <math.h>
#include <stdio.h>
#include "ui.h"
#include "programs.h"

static const char *zone_zh[3] = { "Ⅰ区", "Ⅱ区", "Ⅲ区" };
static const char *zone_en[3] = { "Zone I", "Zone II", "Zone III" };

/* 1. 砂细度模数与级配评定（GB/T 14684 + JGJ 52） */
void finemod(void)
{
    static const double sieve[6] = { 4.75, 2.36, 1.18, 0.60, 0.30, 0.15 };
    static const double zlo[3][6] = {
        { 0,  5, 35, 71, 80, 90 },
        { 0,  0, 10, 41, 70, 90 },
        { 0,  0,  0, 16, 55, 90 },
    };
    static const double zhi[3][6] = {
        { 10, 35, 65, 85,  95, 100 },
        { 10, 25, 50, 70,  92, 100 },
        { 10, 15, 25, 40,  85, 100 },
    };

    for (;;) {
        double mode, m0 = 0.0, m[6], a[6], A[6];

        if (!input_number(L("模式 1=m(g) 2=a% 3=A%",
                            "Mode 1=m(g) 2=a% 3=A%"), &mode)) return;

        if (mode >= 3.0) {
            for (int i = 0; i < 6; i++) {
                char prompt[24];
                snprintf(prompt, sizeof(prompt), L("A%.2f%%", "A%.2f %%"), sieve[i]);
                if (!input_number(prompt, &A[i])) return;
            }
            for (int i = 0; i < 6; i++)
                a[i] = A[i] - (i ? A[i - 1] : 0.0);
        }
        else if (mode >= 2.0) {
            for (int i = 0; i < 6; i++) {
                char prompt[24];
                snprintf(prompt, sizeof(prompt), L("a%.2f%%", "a%.2f %%"), sieve[i]);
                if (!input_number(prompt, &a[i])) return;
            }
            double cum = 0.0;
            for (int i = 0; i < 6; i++) { cum += a[i]; A[i] = cum; }
        }
        else {
            if (!input_number(L("砂样总质量M(g)", "M0 specimen (g)"), &m0)) return;
            for (int i = 0; i < 6; i++) {
                char prompt[24];
                snprintf(prompt, sizeof(prompt), L("m%.2f(g)", "m%.2f (g)"), sieve[i]);
                if (!input_number(prompt, &m[i])) return;
            }
            double sum = 0.0;
            for (int i = 0; i < 6; i++) sum += m[i];
            if (m0 <= 0.0 || sum <= 0.0) {
                report_begin();
                report_add(L("错误: M=0 或 Σm=0", "Error: M0 or sum = 0"));
                if (!report_show()) return;
                continue;
            }
            double cum = 0.0;
            for (int i = 0; i < 6; i++) {
                a[i] = m[i] / m0 * 100.0;
                cum += a[i];
                A[i] = cum;
            }
        }

        report_begin();
        report_add(L("砂细度模数与级配评定", "Sand Fineness & Grading"));
        report_add(L("Step01 输入模式%.0f 已知:", "Step01 mode %.0f given:"), mode);
        if (mode >= 3.0)
            report_add(L("累计筛余A%直接输入", "A% (cumulative) input"));
        else if (mode >= 2.0)
            report_add(L("分计筛余a%直接输入", "a% (retained) input"));
        else
            report_add(L("M=%.1fg 筛余m1-m6", "M0=%.1f g, m1-m6"), m0);

        report_add(L("筛孔 分计a% 累计A% 通过P%", "sieve  a%  A%  P%"));
        for (int i = 0; i < 6; i++)
            report_add(L("%.2f a=%.1f A=%.1f P=%.1f",
                         "%.2f a=%.1f A=%.1f P=%.1f"),
                       sieve[i], a[i], A[i], 100.0 - A[i]);

        if (mode < 2.0) {
            double sum = 0.0;
            for (int i = 0; i < 6; i++) sum += m[i];
            double loss = fabs((m0 - sum) / m0 * 100.0);
            report_add(L("Step02 校核 Σm=%.1f", "Step02 check SUM=%.1f"), sum);
            report_add(L("差率L=%.2f%% ≤1%% %s", "loss L=%.2f%% <=1%% %s"),
                       loss, loss <= 1.0 ? L("合格", "OK") : L("超限重筛", "RETEST"));
        }
        else {
            report_add(L("Step02 校核 Σa=%.1f%%", "Step02 check SUM a=%.1f%%"), A[5]);
            report_add(fabs(A[5] - 100.0) <= 5.0
                       ? L("≈100% 可继续", "~100% continue")
                       : L("偏差大 请核查", "big deviation, check"));
        }

        double num = A[1] + A[2] + A[3] + A[4] + A[5] - 5.0 * A[0];
        double mx = num / (100.0 - A[0]);
        report_add(L("Step03 Mx=[(A2+A3+A4+A5+A6)", "Step03 Mx=(A2.36+A1.18+"));
        report_add(L("-5A1]/(100-A1)", "A0.6+A0.3+A0.15-5A4.75)/(100-A4.75)"));
        report_add(L("=(%.1f-%.1f)/(100-%.1f)", "=(%.1f-%.1f)/(100-%.1f)"),
                   num + 5.0 * A[0], 5.0 * A[0], A[0]);
        report_add(L("=%.1f/%.1f", "=%.1f/%.1f"), num, 100.0 - A[0]);
        report_add(L("Mx=%.2f", "Mx=%.2f"), mx);

        const char *cls;
        if (mx < 0.7)            cls = L("超出范围", "abnormal");
        else if (mx <= 1.5)      cls = L("特细砂", "very fine sand");
        else if (mx <= 2.2)      cls = L("细砂", "fine sand");
        else if (mx <= 3.0)      cls = L("中砂", "medium sand");
        else if (mx <= 3.7)      cls = L("粗砂", "coarse sand");
        else                     cls = L("特粗砂", "very coarse sand");
        report_add(L("Step04 分级: %s", "Step04 class: %s"), cls);

        report_add(L("Step05 级配区评定(A%)", "Step05 grading zone (A%)"));
        int best = -1;
        double best_sum = 999.0;
        for (int z = 0; z < 3; z++) {
            double d[6], dsum = 0.0;
            int crit = 0;
            for (int i = 0; i < 6; i++) {
                if (A[i] < zlo[z][i])      d[i] = zlo[z][i] - A[i];
                else if (A[i] > zhi[z][i]) d[i] = A[i] - zhi[z][i];
                else                       d[i] = 0.0;
                if ((i == 0 || i == 3) && d[i] > 0.0)
                    crit = 1;
                dsum += d[i];
            }
            int pass = !crit && (dsum <= 5.0);
            report_add(L("%s 逐档对照:", "%s check:"),
                       L(zone_zh[z], zone_en[z]));
            for (int i = 0; i < 6; i++)
                report_add(L("%.2f A=%.1f [%.0f-%.0f] %s",
                             "%.2f A=%.1f [%.0f-%.0f] %s"),
                           sieve[i], A[i], zlo[z][i], zhi[z][i],
                           d[i] <= 0.0 ? "OK" : "OUT");
            if (crit)
                report_add(L("%s 4.75或0.60超差 不合格",
                             "%s 4.75/0.60 out FAIL"),
                           L(zone_zh[z], zone_en[z]));
            else
                report_add(L("%s 超差Σ=%.1f≤5%% %s",
                             "%s sum=%.1f<=5%% %s"),
                           L(zone_zh[z], zone_en[z]), dsum,
                           dsum <= 5.0 ? L("合格", "PASS") : L("不合格", "FAIL"));
            if (pass && dsum < best_sum) {
                best = z;
                best_sum = dsum;
            }
        }

        /* 平行试验（可选） */
        double pt;
        if (!input_number(L("平行试验 1=是 0=否", "Parallel test 1=yes 0=no"), &pt))
            return;
        if (pt >= 1.0) {
            double a2[6], A2[6], cum2 = 0.0;
            report_add(L("Step06 平行试验(第二组)", "Step06 parallel test"));
            for (int i = 0; i < 6; i++) {
                char prompt[24];
                snprintf(prompt, sizeof(prompt), L("a2 %.2f%%", "a2 %.2f %%"), sieve[i]);
                if (!input_number(prompt, &a2[i])) return;
                cum2 += a2[i];
                A2[i] = cum2;
            }
            double num2 = A2[1] + A2[2] + A2[3] + A2[4] + A2[5] - 5.0 * A2[0];
            double mx2 = num2 / (100.0 - A2[0]);
            double avg = (mx + mx2) / 2.0;
            double diff = fabs(mx - mx2);
            report_add(L("Mx2=%.2f 平均=%.2f", "Mx2=%.2f avg=%.2f"), mx2, avg);
            report_add(L("差=%.2f %s", "diff=%.2f %s"), diff,
                       diff <= 0.2 ? L("≤0.2 合格", "<=0.2 OK")
                                   : L(">0.2 重做", ">0.2 RETEST"));
        }

        report_add(L("结论: Mx=%.2f %s", "Result: Mx=%.2f %s"), mx, cls);
        if (best >= 0)
            report_add(L("%s 合格(Σd=%.1f≤5%%)", "%s PASS (sum=%.1f<=5%%)"),
                       L(zone_zh[best], zone_en[best]), best_sum);
        else
            report_add(L("三区均不合格 调整级配", "no zone fits, adjust grading"));

        if (!report_show()) return;
    }
}

/* 3. 材料性质换算：密度/孔隙率、吸水/软化、含水率 */
void matprop(void)
{
    for (;;) {
        double mode;
        if (!input_number(L("模式 1=密度 2=吸水 3=含水",
                            "Mode 1=density 2=absorb 3=water"), &mode)) return;

        report_begin();
        report_add(L("材料性质换算", "Material Properties"));
        if (mode >= 3.0) {
            double mw, md;
            if (!input_number(L("湿质量mw(g)", "m wet (g)"), &mw)) return;
            if (!input_number(L("干质量md(g)", "m dry (g)"), &md)) return;
            double w = (mw - md) / md * 100.0;
            report_add(L("已知: mw=%.1f md=%.1f", "Given: mw=%.1f md=%.1f"), mw, md);
            report_add(L("Step01 W=(mw-md)/md*100", "Step01 W=(mw-md)/md*100"));
            report_add(L("=(%.1f-%.1f)/%.1f", "=(%.1f-%.1f)/%.1f"), mw, md, md);
            report_add(L("W=%.1f%%", "W=%.1f%%"), w);
            report_add(L("结论: 含水率W=%.1f%%", "Result: W=%.1f%%"), w);
        }
        else if (mode >= 2.0) {
            double md, mw, rho0, fs, fd;
            if (!input_number(L("干质量md(g)", "m dry (g)"), &md)) return;
            if (!input_number(L("湿质量mw(g)", "m wet (g)"), &mw)) return;
            if (!input_number(L("表观密度ρ0", "rho0 (g/cm3)"), &rho0)) return;
            if (!input_number(L("饱水抗压fs", "f sat (MPa)"), &fs)) return;
            if (!input_number(L("干燥抗压fd", "f dry (MPa)"), &fd)) return;
            double wm = (mw - md) / md * 100.0;
            double wv = wm / 100.0 * rho0;
            double kp = fs / fd;
            report_add(L("已知: md=%.1f mw=%.1f", "Given: md=%.1f mw=%.1f"), md, mw);
            report_add(L("Step01 Wm=(mw-md)/md*100", "Step01 Wm=(mw-md)/md*100"));
            report_add(L("=%.1f%%", "=%.1f%%"), wm);
            report_add(L("Step02 Wv=Wm/100*ρ0", "Step02 Wv=Wm*rho0"));
            report_add(L("=%.3f*%.2f=%.1f%%", "=%.1f*%.2f=%.1f%%"), wm / 100.0, rho0, wv);
            report_add(L("Step03 Kp=fs/fd=%.2f", "Step03 Kp=fs/fd=%.2f"), kp);
            report_add(kp > 0.85 ? L("Kp>0.85 耐水", "Kp>0.85 water-resist")
                                 : L("Kp≤0.85 不耐水", "Kp<=0.85 not resist"));
            report_add(L("结论: Wm=%.1f%% Kp=%.2f", "Result: Wm=%.1f%% Kp=%.2f"), wm, kp);
        }
        else {
            double m, v, v0, mp, vp;
            if (!input_number(L("干质量m(g)", "m dry (g)"), &m)) return;
            if (!input_number(L("密实体V(cm3)", "V solid (cm3)"), &v)) return;
            if (!input_number(L("自然体V0(cm3)", "V0 natural (cm3)"), &v0)) return;
            if (!input_number(L("堆质量m'(g)", "m' pile (g)"), &mp)) return;
            if (!input_number(L("堆体积V0'", "V0' pile (cm3)"), &vp)) return;
            double rho = m / v;
            double rho0 = m / v0;
            double rhop = mp / vp;
            double p = (1.0 - rho0 / rho) * 100.0;
            double pp = (1.0 - rhop / rho0) * 100.0;
            report_add(L("已知: m=%.1f V=%.1f", "Given: m=%.1f V=%.1f"), m, v);
            report_add(L("V0=%.1f m'=%.1f V0'=%.1f", "V0=%.1f m'=%.1f V0'=%.1f"), v0, mp, vp);
            report_add(L("Step01 ρ=m/V=%.2f", "Step01 rho=m/V=%.2f"), rho);
            report_add(L("Step02 ρ0=m/V0=%.2f", "Step02 rho0=m/V0=%.2f"), rho0);
            report_add(L("Step03 ρ0'=m'/V0'=%.2f", "Step03 rho0'=m'/V0'=%.2f"), rhop);
            report_add(L("Step04 P=(1-ρ0/ρ)*100", "Step04 P=(1-rho0/rho)*100"));
            report_add(L("=%.1f%%", "=%.1f%%"), p);
            report_add(L("Step05 P'=(1-ρ0'/ρ0)*100", "Step05 P'=(1-rho0'/rho0)*100"));
            report_add(L("=%.1f%%", "=%.1f%%"), pp);
            report_add(L("结论: ρ=%.2f ρ0=%.2f", "Result: rho=%.2f rho0=%.2f"), rho, rho0);
            report_add(L("P=%.1f%% P'=%.1f%%", "P=%.1f%% P'=%.1f%%"), p, pp);
        }

        if (!report_show()) return;
    }
}

/* 11. 骨料级配：分计转累计 / Ⅱ区评定 */
void aggrade(void)
{
    static const double sieve[6] = { 4.75, 2.36, 1.18, 0.60, 0.30, 0.15 };
    static const double lo[6] = { 0, 0, 10, 41, 70, 90 };
    static const double hi[6] = { 10, 25, 50, 70, 92, 100 };

    for (;;) {
        double mode;
        if (!input_number(L("模式 1=累计 2=Ⅱ区评定",
                            "Mode 1=cum 2=zone II"), &mode)) return;

        report_begin();
        report_add(L("骨料级配", "Aggregate Grading"));
        if (mode >= 2.0) {
            double A[6];
            for (int i = 0; i < 6; i++) {
                char prompt[24];
                snprintf(prompt, sizeof(prompt), L("A%.2f%%", "A%.2f %%"), sieve[i]);
                if (!input_number(prompt, &A[i])) return;
            }
            report_add(L("筛孔 A% Ⅱ区判定", "sieve A% zone II"));
            int ok = 1;
            for (int i = 0; i < 6; i++) {
                int in = (A[i] >= lo[i] && A[i] <= hi[i]);
                if (!in) ok = 0;
                report_add(L("%.2f A=%.1f %s", "%.2f A=%.1f %s"),
                           sieve[i], A[i], in ? "OK" : "OUT");
            }
            report_add(ok ? L("结论: Ⅱ区合格", "Result: ZONE II PASS")
                          : L("结论: Ⅱ区不合格", "Result: ZONE II FAIL"));
        }
        else {
            double a[6], A[6], cum = 0.0;
            for (int i = 0; i < 6; i++) {
                char prompt[24];
                snprintf(prompt, sizeof(prompt), L("a%.2f%%", "a%.2f %%"), sieve[i]);
                if (!input_number(prompt, &a[i])) return;
                cum += a[i];
                A[i] = cum;
            }
            report_add(L("筛孔 分计a% 累计A%", "sieve a% A%"));
            for (int i = 0; i < 6; i++)
                report_add(L("%.2f a=%.1f A=%.1f", "%.2f a=%.1f A=%.1f"),
                           sieve[i], a[i], A[i]);
            report_add(L("结论: 见上表", "Result: see table"));
        }

        if (!report_show()) return;
    }
}
