/* 沥青含量与混凝土总碱量（asphalt/alkali）—— 中英双语版 */
#include "ui.h"
#include "programs.h"

/* 13. 沥青含量：油石比 <-> 沥青含量 / 矿料组成 */
void asphalt(void)
{
    for (;;) {
        double mode;
        if (!input_number(L("1=Pb 2=pa 3=级配", "1=Pb 2=pa 3=agg"), &mode)) return;

        report_begin();
        report_add(L("沥青含量换算", "Asphalt Content"));
        if (mode >= 3.0) {
            double a, b, c;
            if (!input_number(L("矿粉质量(g)", "m powder (g)"), &a)) return;
            if (!input_number(L("砂质量(g)", "m sand (g)"), &b)) return;
            if (!input_number(L("碎石质量(g)", "m gravel (g)"), &c)) return;
            double s = a + b + c;
            report_add(L("已知: 矿粉=%.0f", "Given: powder=%.0f"), a);
            report_add(L("砂=%.0f 碎石=%.0f", "sand=%.0f gravel=%.0f"), b, c);
            report_add(L("Step01 Σ=%.0f", "Step01 SUM=%.0f"), s);
            report_add(L("级配表: 矿粉 %.1f%%", "TABLE: powder %.1f%%"), a / s * 100.0);
            report_add(L("砂 %.1f%%", "sand %.1f%%"), b / s * 100.0);
            report_add(L("碎石 %.1f%%", "gravel %.1f%%"), c / s * 100.0);
            report_add(L("结论: 见级配表", "Result: see table"));
        }
        else if (mode >= 2.0) {
            double pb;
            if (!input_number(L("沥青含量Pb%", "Pb asphalt %"), &pb)) return;
            double pa = pb / (100.0 - pb) * 100.0;
            report_add(L("已知: Pb=%.1f%%", "Given: Pb=%.1f%%"), pb);
            report_add(L("Step01 pa=Pb/(100-Pb)*100", "Step01 pa=Pb/(100-Pb)*100"));
            report_add(L("=%.1f/%.1f*100", "=%.1f/(%.1f)*100"), pb, 100.0 - pb);
            report_add(L("pa=%.1f%%", "pa=%.1f%%"), pa);
            report_add(L("结论: pa=%.1f%%", "Result: pa=%.1f%%"), pa);
        }
        else {
            double pa;
            if (!input_number(L("油石比pa%", "pa oil-stone %"), &pa)) return;
            double pb = pa / (100.0 + pa) * 100.0;
            report_add(L("已知: pa=%.1f%%", "Given: pa=%.1f%%"), pa);
            report_add(L("Step01 Pb=pa/(100+pa)*100", "Step01 Pb=pa/(100+pa)*100"));
            report_add(L("=%.1f/%.1f*100", "=%.1f/(%.1f)*100"), pa, 100.0 + pa);
            report_add(L("Pb=%.1f%%", "Pb=%.1f%%"), pb);
            report_add(L("结论: Pb=%.1f%%", "Result: Pb=%.1f%%"), pb);
        }

        if (!report_show()) return;
    }
}

/* 15. 混凝土总碱含量（≤3.0 kg/m3） */
void alkali(void)
{
    for (;;) {
        double mc, ac, mf, af, ma, aa;
        if (!input_number(L("Mc水泥kg", "Mc cement kg"), &mc)) return;
        if (!input_number(L("水泥碱含量%", "AC alkali %"), &ac)) return;
        if (!input_number(L("Mf掺和料 0=无", "Mf add kg (0=skip)"), &mf)) return;
        if (!input_number(L("掺和料碱%", "AF alkali %"), &af)) return;
        if (!input_number(L("Ma外加剂 0=无", "Ma agent kg (0=skip)"), &ma)) return;
        if (!input_number(L("外加剂碱%", "AA alkali %"), &aa)) return;

        double total = mc * ac / 100.0
                     + mf * af / 200.0
                     + ma * aa / 200.0;

        report_begin();
        report_add(L("混凝土总碱含量", "Alkali Content"));
        report_add(L("已知: Mc=%.0f AC=%.2f%%", "Given: Mc=%.0f AC=%.2f%%"), mc, ac);
        report_add(L("Mf=%.0f Ma=%.0f", "Mf=%.0f Ma=%.0f"), mf, ma);
        report_add(L("Step01 A=Mc*AC/100+", "Step01 A=Mc*AC/100+"));
        report_add(L("Mf*AF/200+Ma*AA/200", "Mf*AF/200+Ma*AA/200"));
        report_add(L("=%.2f+%.2f+%.2f", "=%.2f+%.2f+%.2f"),
                   mc * ac / 100.0, mf * af / 200.0, ma * aa / 200.0);
        report_add(L("A=%.2f kg/m3", "A=%.2f kg/m3"), total);
        report_add(total <= 3.0 ? L("A≤3.0 合格", "A<=3.0 OK")
                                : L("A>3.0 超标", "A>3.0 OVER"));
        report_add(L("结论: A=%.2f kg/m3", "Result: A=%.2f kg/m3"), total);

        if (!report_show()) return;
    }
}
