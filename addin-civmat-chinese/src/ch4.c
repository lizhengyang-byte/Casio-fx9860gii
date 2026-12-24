/* 钢材、砖与石材（rebar/brick/stone/steelwt）—— 中英双语版 */
#include "ui.h"
#include "programs.h"

/* 9. 钢筋拉伸性能 GB/T 228.1 */
void rebar(void)
{
    for (;;) {
        double fy, fm, s0, l0, l1;
        if (!input_number(L("Fy屈服荷载kN", "Fy yield kN"), &fy)) return;
        if (!input_number(L("Fm最大荷载kN", "Fm max kN"), &fm)) return;
        if (!input_number(L("S0截面积mm²", "S0 mm^2"), &s0)) return;
        if (!input_number(L("L0原始标距", "L0 mm"), &l0)) return;
        if (!input_number(L("L1断后标距", "L1 mm"), &l1)) return;

        double rel = fy / s0 * 1000.0;
        double rm = fm / s0 * 1000.0;
        double a = (l1 - l0) / l0 * 100.0;
        double q = rel / rm;
        double sq = rm / rel;

        report_begin();
        report_add(L("钢筋拉伸 GB/T228.1", "Rebar GB/T228.1"));
        report_add(L("已知: Fy=%.1f Fm=%.1f", "Given: Fy=%.1f Fm=%.1f"), fy, fm);
        report_add(L("S0=%.1f L0=%.0f L1=%.0f", "S0=%.1f L0=%.0f L1=%.0f"), s0, l0, l1);
        report_add(L("Step01 ReL=Fy/S0*1000", "Step01 ReL=Fy/S0*1000"));
        report_add(L("=%.1f/%.1f*1000=%.1f MPa", "=%.1f/%.1f*1000=%.1f MPa"),
                   fy, s0, rel);
        report_add(L("Step02 Rm=Fm/S0*1000", "Step02 Rm=Fm/S0*1000"));
        report_add(L("=%.1f/%.1f*1000=%.1f MPa", "=%.1f/%.1f*1000=%.1f MPa"),
                   fm, s0, rm);
        report_add(L("Step03 A=(L1-L0)/L0*100", "Step03 A=(L1-L0)/L0*100"));
        report_add(L("=%.1f%%", "=%.1f%%"), a);
        report_add(L("Step04 ReL/Rm=%.3f", "Step04 ReL/Rm=%.3f"), q);
        report_add(L("Step05 Rm/ReL=%.3f", "Step05 Rm/ReL=%.3f"), sq);
        report_add(sq >= 1.25 ? L("≥1.25 抗震合格", ">=1.25 seismic OK")
                              : L("<1.25 抗震不合格", "<1.25 seismic FAIL"));
        report_add(L("结论: ReL=%.1f Rm=%.1f A=%.1f%%",
                     "Result: ReL=%.1f Rm=%.1f A=%.1f%%"), rel, rm, a);

        if (!report_show()) return;
    }
}

/* 10. 砖强度等级 GB/T 5101（简化均值-最小值法） */
void brick(void)
{
    for (;;) {
        double favg, fmin, fk;
        if (!input_number(L("抗压均值favg", "f_avg MPa"), &favg)) return;
        if (!input_number(L("抗压最小fmin", "f_min MPa"), &fmin)) return;
        if (!input_number(L("等级值fk MPa", "fk grade MPa"), &fk)) return;

        double rhs = 0.8 * fk;
        report_begin();
        report_add(L("砖强度等级 GB/T5101", "Brick Grade GB/T5101"));
        report_add(L("已知: favg=%.1f", "Given: f_avg=%.1f"), favg);
        report_add(L("fmin=%.1f fk=%.1f", "f_min=%.1f fk=%.1f"), fmin, fk);
        report_add(L("Step01 favg≥fk ?", "Step01 f_avg>=fk ?"));
        report_add(favg >= fk ? L("均值合格", "avg OK") : L("均值不合格", "avg FAIL"));
        report_add(L("Step02 fmin≥0.8*fk", "Step02 f_min>=0.8*fk"));
        report_add(L("=%.1f≥%.1f %s", "=%.1f>=%.1f %s"), fmin, rhs,
                   fmin >= rhs ? L("合格", "OK") : L("不合格", "FAIL"));
        report_add(favg >= fk && fmin >= rhs
                   ? L("结论: 强度等级合格", "Result: GRADE PASS")
                   : L("结论: 强度等级不合格", "Result: GRADE FAIL"));

        if (!report_show()) return;
    }
}

/* 12. 石材强度等级 MU */
void stone(void)
{
    for (;;) {
        double f;
        if (!input_number(L("饱水抗压f MPa", "f sat MPa"), &f)) return;

        const char *g;
        if (f >= 100.0)      g = L("MU100", "MU100");
        else if (f >= 80.0)  g = L("MU80", "MU80");
        else if (f >= 60.0)  g = L("MU60", "MU60");
        else if (f >= 50.0)  g = L("MU50", "MU50");
        else if (f >= 40.0)  g = L("MU40", "MU40");
        else if (f >= 30.0)  g = L("MU30", "MU30");
        else if (f >= 20.0)  g = L("MU20", "MU20");
        else                 g = L("低于MU20 不合格", "below MU20 FAIL");

        report_begin();
        report_add(L("石材强度等级", "Stone Grade"));
        report_add(L("已知: f=%.1f MPa", "Given: f=%.1f MPa"), f);
        report_add(L("Step01 对照MU等级表", "Step01 match MU class"));
        report_add(L("f=%.1f -> %s", "f=%.1f -> %s"), f, g);
        report_add(L("结论: %s", "Result: %s"), g);

        if (!report_show()) return;
    }
}

/* 14. 钢筋理论质量 GB 1499.2 */
void steelwt(void)
{
    for (;;) {
        double mode, d;
        if (!input_number(L("1=每米 2=批量", "1=per m 2=batch"), &mode)) return;
        if (!input_number(L("直径d(mm)", "d mm"), &d)) return;

        double g = 0.00617 * d * d;
        report_begin();
        report_add(L("钢筋理论质量", "Steel Bar Mass"));
        report_add(L("已知: d=%.0f mm", "Given: d=%.0f mm"), d);
        report_add(L("Step01 G=0.00617*d²", "Step01 G=0.00617*d^2"));
        report_add(L("=0.00617*%.0f²=%.3f", "=0.00617*%.0f^2=%.3f"), d, g);
        report_add(L("G=%.3f kg/m", "G=%.3f kg/m"), g);

        if (mode >= 2.0) {
            double l, n;
            if (!input_number(L("长度L(m)", "L m"), &l)) return;
            if (!input_number(L("根数N", "N bars"), &n)) return;
            double w = g * l * n;
            report_add(L("Step02 W=G*L*N", "Step02 W=G*L*N"));
            report_add(L("=%.3f*%.0f*%.0f=%.1f kg", "=%.3f*%.0f*%.0f=%.1f kg"),
                       g, l, n, w);
            report_add(L("结论: W=%.1f kg", "Result: W=%.1f kg"), w);
        }
        else {
            report_add(L("结论: G=%.3f kg/m", "Result: G=%.3f kg/m"), g);
        }

        if (!report_show()) return;
    }
}
