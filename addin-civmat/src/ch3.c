/* Cementitious materials (cemstr/cemqual/mortar/concqual) */
#include "ui.h"
#include "programs.h"

/* 4. Cement strength: fce / W/B / fcu (Bolomey, no logs needed) */
void cemstr(void)
{
    for (;;) {
        double mode;
        if (!input_number("1=fce 2=W/B 3=fcu", &mode)) return;

        report_begin();
        report_add("Cement Strength");
        if (mode >= 3.0) {
            double fce, wb, aa, ab, t;
            if (!input_number("FCE MPa", &fce)) return;
            if (!input_number("W/B", &wb)) return;
            if (!input_number("agg 1=cru 2=peb", &t)) return;
            if (t >= 2.0) { aa = 0.49; ab = 0.13; }
            else          { aa = 0.53; ab = 0.20; }
            double cw = 1.0 / wb;
            double fcu = aa * fce * (cw - ab);
            report_add("Given: fce=%.1f W/B=%.3f", fce, wb);
            report_add("Step01: C/W=1/(W/B)=%.3f", cw);
            report_add("Step02: fcu=aa*fce(C/W-ab)");
            report_add("=%.2f*%.1f(%.3f-%.2f)", aa, fce, cw, ab);
            report_add("fcu=%.1f MPa", fcu);
            report_add("Result: fcu=%.1f MPa", fcu);
        }
        else if (mode >= 2.0) {
            double fce, fcu0, aa, ab, t;
            if (!input_number("FCE MPa", &fce)) return;
            if (!input_number("FCU0 MPa", &fcu0)) return;
            if (!input_number("agg 1=cru 2=peb", &t)) return;
            if (t >= 2.0) { aa = 0.49; ab = 0.13; }
            else          { aa = 0.53; ab = 0.20; }
            double wb = aa * fce / (fcu0 + aa * ab * fce);
            report_add("Given: fce=%.1f fcu0=%.1f", fce, fcu0);
            report_add("Step01: W/B=aa*fce/");
            report_add("(fcu0+aa*ab*fce)");
            report_add("=%.2f*%.1f/(%.1f+%.4f)",
                       aa, fce, fcu0, aa * ab * fce);
            report_add("W/B=%.3f", wb);
            report_add("Result: W/B=%.3f", wb);
        }
        else {
            double fceg, gc;
            if (!input_number("FCEG MPa", &fceg)) return;
            if (!input_number("gc (0=auto)", &gc)) return;
            if (gc <= 0.0) {
                if (fceg == 32.5)      gc = 1.12;
                else if (fceg == 42.5) gc = 1.16;
                else if (fceg == 52.5) gc = 1.10;
                else                   gc = 1.0;
            }
            double fce = gc * fceg;
            report_add("Given: fce,g=%.0f gc=%.2f", fceg, gc);
            report_add("Step01: fce=gc*fce,g");
            report_add("=%.2f*%.0f=%.1f MPa", gc, fceg, fce);
            report_add("Result: fce=%.1f MPa", fce);
        }

        if (!report_show()) return;
    }
}

/* 5. Cement grade check GB 175 (simplified average method) */
void cemqual(void)
{
    for (;;) {
        double fk, fp, fz, fkz;
        if (!input_number("fk grade MPa", &fk)) return;
        if (!input_number("fcm press avg", &fp)) return;
        if (!input_number("fz flex avg", &fz)) return;
        if (!input_number("fkz flex std", &fkz)) return;

        report_begin();
        report_add("Cement Grade GB175");
        report_add("Given: fk=%.1f fcm=%.1f", fk, fp);
        report_add("fz=%.1f fkz=%.1f", fz, fkz);
        report_add("Step01: fcm>=fk ?");
        report_add(fp >= fk ? "press OK" : "press FAIL");
        report_add("Step02: fz>=fkz ?");
        report_add(fz >= fkz ? "flex OK" : "flex FAIL");
        report_add(fp >= fk && fz >= fkz ? "Result: GRADE PASS"
                                         : "Result: GRADE FAIL");

        if (!report_show()) return;
    }
}

/* 8. Masonry mortar JGJ/T 98 (simplified) */
void mortar(void)
{
    for (;;) {
        double f2, sig, fce, qa;
        if (!input_number("f2 MPa", &f2)) return;
        if (!input_number("sigma (0=2.5)", &sig)) return;
        if (sig <= 0.0) sig = 2.5;
        if (!input_number("FCE MPa", &fce)) return;
        if (!input_number("QA (0=350)", &qa)) return;
        if (qa <= 0.0) qa = 350.0;

        double fm0 = f2 + 0.645 * sig;
        double qc = 1000.0 * (fm0 + 15.09) / (3.03 * fce);
        double qd = qa - qc;
        double r1 = qd / qc;
        double r2 = 1000.0 / qc;

        report_begin();
        report_add("Masonry Mortar JGJ/T98");
        report_add("Given: f2=%.1f sig=%.1f", f2, sig);
        report_add("fce=%.1f QA=%.0f", fce, qa);
        report_add("Step01: fm,0=f2+0.645*sig");
        report_add("=%.1f+0.645*%.1f=%.1f", f2, sig, fm0);
        report_add("Step02: Qc=1000(fm,0+15.09)");
        report_add("/(3.03*fce)");
        report_add("=1000(%.2f)/%.2f", fm0 + 15.09, 3.03 * fce);
        report_add("Qc=%.1f kg/m3", qc);
        report_add("Step03: Qd=QA-Qc=%.1f", qd);
        report_add("Step04: Qs=1000 kg/m3");
        report_add("TABLE: C=%.1f LIME=%.1f", qc, qd);
        report_add("SAND=1000");
        report_add("C:LIME:SAND=1:%.2f:%.2f", r1, r2);
        report_add("Result: Qc=%.1f kg/m3", qc);

        if (!report_show()) return;
    }
}

/* 6. Concrete strength statistical evaluation GB/T 50107 */
void concqual(void)
{
    for (;;) {
        double mode;
        if (!input_number("1=SD 2=nonSD 3=S2", &mode)) return;

        report_begin();
        report_add("Concrete Grade 50107");
        if (mode >= 3.0) {
            double n, sf, sf2;
            if (!input_number("n groups", &n)) return;
            if (!input_number("SUM f", &sf)) return;
            if (!input_number("SUM f^2", &sf2)) return;
            double s2 = (sf2 - sf * sf / n) / (n - 1.0);
            report_add("Step01: S^2=(SUMf2-(SUMf)^2");
            report_add("/n)/(n-1)");
            report_add("=%.2f", s2);
            report_add("Step02: S=SQRT(S^2)");
            report_add("(use calc sqrt, input)");
            double s;
            if (!input_number("S input", &s)) return;
            report_add("S=%.2f", s);
            report_add("Result: S=%.2f", s);
        }
        else if (mode >= 2.0) {
            double mf, fk, l3, l4, fmin;
            if (!input_number("mfcu MPa", &mf)) return;
            if (!input_number("fcu,k MPa", &fk)) return;
            if (!input_number("l3 (1.15)", &l3)) return;
            if (!input_number("l4 (0.95)", &l4)) return;
            if (!input_number("fcu,min", &fmin)) return;
            double rhs1 = l3 * fk, rhs2 = l4 * fk;
            report_add("Step01: mfcu>=l3*fcu,k");
            report_add("%.1f>=%.1f %s", mf, rhs1,
                       mf >= rhs1 ? "OK" : "FAIL");
            report_add("Step02: fcu,min>=l4*fcu,k");
            report_add("%.1f>=%.1f %s", fmin, rhs2,
                       fmin >= rhs2 ? "OK" : "FAIL");
            report_add(mf >= rhs1 && fmin >= rhs2
                       ? "Result: PASS" : "Result: FAIL");
        }
        else {
            double mf, fk, l1, l2, s, fmin;
            if (!input_number("mfcu MPa", &mf)) return;
            if (!input_number("fcu,k MPa", &fk)) return;
            if (!input_number("l1", &l1)) return;
            if (!input_number("l2", &l2)) return;
            if (!input_number("sfcu MPa", &s)) return;
            if (!input_number("fcu,min", &fmin)) return;
            double rhs1 = fk + l1 * s, rhs2 = l2 * fk;
            report_add("Step01: mfcu>=fcu,k+l1*sf");
            report_add("%.1f>=%.1f %s", mf, rhs1,
                       mf >= rhs1 ? "OK" : "FAIL");
            report_add("Step02: fcu,min>=l2*fcu,k");
            report_add("%.1f>=%.1f %s", fmin, rhs2,
                       fmin >= rhs2 ? "OK" : "FAIL");
            report_add(mf >= rhs1 && fmin >= rhs2
                       ? "Result: PASS" : "Result: FAIL");
        }

        if (!report_show()) return;
    }
}
