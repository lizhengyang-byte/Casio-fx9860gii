/* 水泥与砂浆、混凝土强度评定（cemstr/cemqual/mortar/concqual）—— 中英双语版 */
#include <math.h>
#include "ui.h"
#include "programs.h"

/* 4. 水泥强度参数：fce / W/B / fcu（鲍罗米式） */
void cemstr(void)
{
    for (;;) {
        double mode;
        if (!input_number(L("模式 1=fce 2=W/B 3=fcu",
                            "Mode 1=fce 2=W/B 3=fcu"), &mode)) return;

        report_begin();
        report_add(L("水泥强度参数", "Cement Strength"));
        if (mode >= 3.0) {
            double fce, wb, aa, ab, t;
            if (!input_number(L("fce实测MPa", "fce MPa"), &fce)) return;
            if (!input_number(L("水胶比W/B", "W/B"), &wb)) return;
            if (!input_number(L("骨料 1=碎 2=卵", "agg 1=crushed 2=pebble"), &t)) return;
            if (t >= 2.0) { aa = 0.49; ab = 0.13; }
            else          { aa = 0.53; ab = 0.20; }
            double cw = 1.0 / wb;
            double fcu = aa * fce * (cw - ab);
            report_add(L("已知: fce=%.1f W/B=%.3f", "Given: fce=%.1f W/B=%.3f"), fce, wb);
            report_add(L("Step01 C/W=1/(W/B)=%.3f", "Step01 C/W=1/(W/B)=%.3f"), cw);
            report_add(L("Step02 fcu=αa*fce*(C/W-αb)", "Step02 fcu=aa*fce*(C/W-ab)"));
            report_add(L("=%.2f*%.1f*(%.3f-%.2f)", "=%.2f*%.1f*(%.3f-%.2f)"),
                       aa, fce, cw, ab);
            report_add(L("fcu=%.1f MPa", "fcu=%.1f MPa"), fcu);
            report_add(L("结论: fcu=%.1f MPa", "Result: fcu=%.1f MPa"), fcu);
        }
        else if (mode >= 2.0) {
            double fce, fcu0, aa, ab, t;
            if (!input_number(L("fce实测MPa", "fce MPa"), &fce)) return;
            if (!input_number(L("配置fcu0 MPa", "fcu0 MPa"), &fcu0)) return;
            if (!input_number(L("骨料 1=碎 2=卵", "agg 1=crushed 2=pebble"), &t)) return;
            if (t >= 2.0) { aa = 0.49; ab = 0.13; }
            else          { aa = 0.53; ab = 0.20; }
            double wb = aa * fce / (fcu0 + aa * ab * fce);
            report_add(L("已知: fce=%.1f fcu0=%.1f", "Given: fce=%.1f fcu0=%.1f"), fce, fcu0);
            report_add(L("Step01 W/B=αa*fce/", "Step01 W/B=aa*fce/"));
            report_add(L("(fcu0+αa*αb*fce)", "(fcu0+aa*ab*fce)"));
            report_add(L("=%.2f*%.1f/(%.1f+%.4f)", "=%.2f*%.1f/(%.1f+%.4f)"),
                       aa, fce, fcu0, aa * ab * fce);
            report_add(L("W/B=%.3f", "W/B=%.3f"), wb);
            report_add(L("结论: W/B=%.3f", "Result: W/B=%.3f"), wb);
        }
        else {
            double fceg, gc;
            if (!input_number(L("水泥等级fce,g", "fce,g MPa"), &fceg)) return;
            if (!input_number(L("γc 0=自动", "gc (0=auto)"), &gc)) return;
            if (gc <= 0.0) {
                if (fceg == 32.5)      gc = 1.12;
                else if (fceg == 42.5) gc = 1.16;
                else if (fceg == 52.5) gc = 1.10;
                else                   gc = 1.0;
            }
            double fce = gc * fceg;
            report_add(L("已知: fce,g=%.0f γc=%.2f", "Given: fce,g=%.0f gc=%.2f"), fceg, gc);
            report_add(L("Step01 fce=γc*fce,g", "Step01 fce=gc*fce,g"));
            report_add(L("=%.2f*%.0f=%.1f MPa", "=%.2f*%.0f=%.1f MPa"), gc, fceg, fce);
            report_add(L("结论: fce=%.1f MPa", "Result: fce=%.1f MPa"), fce);
        }

        if (!report_show()) return;
    }
}

/* 5. 水泥等级评定 GB175（简化均值法） */
void cemqual(void)
{
    for (;;) {
        double fk, fp, fz, fkz;
        if (!input_number(L("等级值fk MPa", "fk grade MPa"), &fk)) return;
        if (!input_number(L("抗压均值fcm", "fcm press avg"), &fp)) return;
        if (!input_number(L("抗折均值fz", "fz flex avg"), &fz)) return;
        if (!input_number(L("抗折标准fkz", "fkz flex std"), &fkz)) return;

        report_begin();
        report_add(L("水泥等级评定 GB175", "Cement Grade GB175"));
        report_add(L("已知: fk=%.1f fcm=%.1f", "Given: fk=%.1f fcm=%.1f"), fk, fp);
        report_add(L("fz=%.1f fkz=%.1f", "fz=%.1f fkz=%.1f"), fz, fkz);
        report_add(L("Step01 抗压 fcm≥fk ?", "Step01 fcm>=fk ?"));
        report_add(fp >= fk ? L("抗压合格", "press OK") : L("抗压不合格", "press FAIL"));
        report_add(L("Step02 抗折 fz≥fkz ?", "Step02 fz>=fkz ?"));
        report_add(fz >= fkz ? L("抗折合格", "flex OK") : L("抗折不合格", "flex FAIL"));
        report_add(fp >= fk && fz >= fkz ? L("结论: 等级评定合格", "Result: GRADE PASS")
                                         : L("结论: 等级评定不合格", "Result: GRADE FAIL"));

        if (!report_show()) return;
    }
}

/* 8. 砌筑砂浆配合比 JGJ/T 98（简化） */
void mortar(void)
{
    for (;;) {
        double f2, sig, fce, qa;
        if (!input_number(L("砂浆强度f2 MPa", "f2 MPa"), &f2)) return;
        if (!input_number(L("σ 0=取2.5", "sigma (0=2.5)"), &sig)) return;
        if (sig <= 0.0) sig = 2.5;
        if (!input_number(L("fce实测MPa", "fce MPa"), &fce)) return;
        if (!input_number(L("QA 0=取350", "QA (0=350)"), &qa)) return;
        if (qa <= 0.0) qa = 350.0;

        double fm0 = f2 + 0.645 * sig;
        double qc = 1000.0 * (fm0 + 15.09) / (3.03 * fce);
        double qd = qa - qc;
        double r1 = qd / qc;
        double r2 = 1000.0 / qc;

        report_begin();
        report_add(L("砌筑砂浆 JGJ/T98", "Masonry Mortar JGJ/T98"));
        report_add(L("已知: f2=%.1f σ=%.1f", "Given: f2=%.1f sigma=%.1f"), f2, sig);
        report_add(L("fce=%.1f QA=%.0f", "fce=%.1f QA=%.0f"), fce, qa);
        report_add(L("Step01 fm0=f2+0.645σ", "Step01 fm,0=f2+0.645*sigma"));
        report_add(L("=%.1f+0.645*%.1f=%.1f", "=%.1f+0.645*%.1f=%.1f"), f2, sig, fm0);
        report_add(L("Step02 Qc=1000*(fm0+15.09)", "Step02 Qc=1000(fm,0+15.09)"));
        report_add(L("/(3.03*fce)", "/(3.03*fce)"));
        report_add(L("=1000*%.2f/%.2f", "=1000(%.2f)/%.2f"), fm0 + 15.09, 3.03 * fce);
        report_add(L("Qc=%.1f kg/m3", "Qc=%.1f kg/m3"), qc);
        report_add(L("Step03 Qd=QA-Qc=%.1f", "Step03 Qd=QA-Qc=%.1f"), qd);
        report_add(L("Step04 Qs=1000 kg/m3", "Step04 Qs=1000 kg/m3"));
        report_add(L("配比表: C=%.1f 石灰=%.1f", "TABLE: C=%.1f LIME=%.1f"), qc, qd);
        report_add(L("砂=1000", "SAND=1000"));
        report_add(L("C:石灰:砂=1:%.2f:%.2f", "C:LIME:SAND=1:%.2f:%.2f"), r1, r2);
        report_add(L("结论: Qc=%.1f kg/m3", "Result: Qc=%.1f kg/m3"), qc);

        if (!report_show()) return;
    }
}

/* 6. 混凝土强度统计评定 GB/T 50107 */
void concqual(void)
{
    for (;;) {
        double mode;
        if (!input_number(L("1=标准差 2=非统计 3=方差",
                            "1=SD 2=nonSD 3=var"), &mode)) return;

        report_begin();
        report_add(L("混凝土强度评定 50107", "Concrete Grade 50107"));
        if (mode >= 3.0) {
            double n, sf, sf2;
            if (!input_number(L("组数n", "n groups"), &n)) return;
            if (!input_number(L("Σf 总和", "SUM f"), &sf)) return;
            if (!input_number(L("Σf² 平方和", "SUM f^2"), &sf2)) return;
            double s2 = (sf2 - sf * sf / n) / (n - 1.0);
            double s = sqrt(s2);
            report_add(L("Step01 S²=(Σf²-(Σf)²/n)", "Step01 S^2=(SUMf2-(SUMf)^2/n)"));
            report_add(L("/(n-1)=%.2f", "/(n-1)=%.2f"), s2);
            report_add(L("Step02 S=√(S²)=%.2f", "Step02 S=sqrt(S^2)=%.2f"), s);
            report_add(L("结论: S=%.2f", "Result: S=%.2f"), s);
        }
        else if (mode >= 2.0) {
            double mf, fk, l3, l4, fmin;
            if (!input_number(L("mfcu均值", "mfcu MPa"), &mf)) return;
            if (!input_number(L("fcu,k MPa", "fcu,k MPa"), &fk)) return;
            if (!input_number(L("λ3 (常1.15)", "l3 (1.15)"), &l3)) return;
            if (!input_number(L("λ4 (常0.95)", "l4 (0.95)"), &l4)) return;
            if (!input_number(L("fcu,min", "fcu,min"), &fmin)) return;
            double rhs1 = l3 * fk, rhs2 = l4 * fk;
            report_add(L("Step01 mfcu≥λ3*fcu,k", "Step01 mfcu>=l3*fcu,k"));
            report_add(L("%.1f≥%.1f %s", "%.1f>=%.1f %s"), mf, rhs1,
                       mf >= rhs1 ? L("合格", "OK") : L("不合格", "FAIL"));
            report_add(L("Step02 fcu,min≥λ4*fcu,k", "Step02 fcu,min>=l4*fcu,k"));
            report_add(L("%.1f≥%.1f %s", "%.1f>=%.1f %s"), fmin, rhs2,
                       fmin >= rhs2 ? L("合格", "OK") : L("不合格", "FAIL"));
            report_add(mf >= rhs1 && fmin >= rhs2
                       ? L("结论: 评定合格", "Result: PASS")
                       : L("结论: 评定不合格", "Result: FAIL"));
        }
        else {
            double mf, fk, l1, l2, s, fmin;
            if (!input_number(L("mfcu均值", "mfcu MPa"), &mf)) return;
            if (!input_number(L("fcu,k MPa", "fcu,k MPa"), &fk)) return;
            if (!input_number(L("λ1 系数", "l1"), &l1)) return;
            if (!input_number(L("λ2 系数", "l2"), &l2)) return;
            if (!input_number(L("sfcu标准差", "sfcu MPa"), &s)) return;
            if (!input_number(L("fcu,min", "fcu,min"), &fmin)) return;
            double rhs1 = fk + l1 * s, rhs2 = l2 * fk;
            report_add(L("Step01 mfcu≥fcu,k+λ1*sf", "Step01 mfcu>=fcu,k+l1*sf"));
            report_add(L("%.1f≥%.1f %s", "%.1f>=%.1f %s"), mf, rhs1,
                       mf >= rhs1 ? L("合格", "OK") : L("不合格", "FAIL"));
            report_add(L("Step02 fcu,min≥λ2*fcu,k", "Step02 fcu,min>=l2*fcu,k"));
            report_add(L("%.1f≥%.1f %s", "%.1f>=%.1f %s"), fmin, rhs2,
                       fmin >= rhs2 ? L("合格", "OK") : L("不合格", "FAIL"));
            report_add(mf >= rhs1 && fmin >= rhs2
                       ? L("结论: 评定合格", "Result: PASS")
                       : L("结论: 评定不合格", "Result: FAIL"));
        }

        if (!report_show()) return;
    }
}
