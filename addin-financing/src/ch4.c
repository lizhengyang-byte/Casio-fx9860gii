/* Chapter 4: scheme comparison, value engineering, depreciation */
#include <stdio.h>
#include "ui.h"
#include "programs.h"

/* 13. Scheme comparison: NPV / dIRR / present cost */
void scheme(void)
{
    for (;;) {
        double mode;
        if (!input_number("1=NPV 2=dIRR 3=PC", &mode)) return;

        report_begin();
        report_add("Scheme Compare");
        if (mode >= 3.0) {
            /* present cost: PC=I0+C(P/A,i,n) */
            double I0, c, i, n;
            if (!input_number("I0 invest", &I0)) return;
            if (!input_number("cost/yr", &c)) return;
            if (!input_number("i (decimal)", &i)) return;
            if (!input_number("n years", &n)) return;
            double d = 1.0;
            for (int t = 0; t < (int)n; t++)
                d *= (1.0 + i);
            double pa = (d - 1.0) / (i * d);
            double pc = I0 + c * pa;
            report_add("Given: I0=%.2f C=%.2f", I0, c);
            report_add("i=%.4f n=%.0f", i, n);
            report_add("Step 1: (P/A)=%.4f", pa);
            report_add("Step 2: PC=I0+C(P/A)");
            report_add("=%.2f+%.2f*%.4f", I0, c, pa);
            report_add("PC=%.2f", pc);
            report_add("Smaller PC is better");
            report_add("Result: PC=%.2f", pc);
        }
        else if (mode >= 2.0) {
            double i1, dn1, i2, dn2, ic;
            if (!input_number("i1", &i1)) return;
            if (!input_number("dNPV1>0", &dn1)) return;
            if (!input_number("i2", &i2)) return;
            if (!input_number("dNPV2<0", &dn2)) return;
            if (!input_number("ic benchmark", &ic)) return;
            double dirr = i1 + (i2 - i1) * dn1 / (dn1 - dn2);
            report_add("Given: i1=%.4f dNPV1=%.2f", i1, dn1);
            report_add("i2=%.4f dNPV2=%.2f", i2, dn2);
            report_add("Step: dIRR=i1+dNPV1(i2-i1)");
            report_add("/(dNPV1-dNPV2)");
            report_add("=%.4f+%.2f*%.4f/%.2f",
                       i1, dn1, i2 - i1, dn1 - dn2);
            report_add("dIRR=%.6f", dirr);
            report_add("ic=%.4f", ic);
            report_add(dirr >= ic ? "dIRR>=ic: big inv better"
                                  : "dIRR<ic: small inv better");
            report_add("Result: dIRR=%.4f%%", dirr * 100.0);
        }
        else {
            double a, b;
            if (!input_number("NPVA", &a)) return;
            if (!input_number("NPVB", &b)) return;
            report_add("Given: NPVA=%.2f NPVB=%.2f", a, b);
            report_add(a > b ? "NPVA>NPVB: A better"
                             : "NPVB>=NPVA: B better");
            report_add("Result: %s", a > b ? "A BETTER" : "B BETTER");
        }

        if (!report_show()) return;
    }
}

/* 14. Unequal lives: annual value comparison */
void lifenav(void)
{
    for (;;) {
        double mode;
        if (!input_number("1=NAV cmp 2=NPV>NAV", &mode)) return;

        report_begin();
        report_add("Unequal Lives (NAV)");
        if (mode >= 2.0) {
            double i, n, npv;
            if (!input_number("i (decimal)", &i)) return;
            if (!input_number("n years", &n)) return;
            if (!input_number("NPV", &npv)) return;
            double d = 1.0;
            for (int t = 0; t < (int)n; t++)
                d *= (1.0 + i);
            double ap = i * d / (d - 1.0);
            double nav = npv * ap;
            report_add("Given: NPV=%.2f", npv);
            report_add("i=%.4f n=%.0f", i, n);
            report_add("Step 1: (A/P)=%.4f", ap);
            report_add("Step 2: NAV=NPV(A/P)");
            report_add("=%.2f*%.4f", npv, ap);
            report_add("NAV=%.2f", nav);
            report_add("Compare NAV: bigger wins");
            report_add("Result: NAV=%.2f", nav);
        }
        else {
            double a, b;
            if (!input_number("NAV1", &a)) return;
            if (!input_number("NAV2", &b)) return;
            report_add("Given: NAV1=%.2f NAV2=%.2f", a, b);
            report_add(a > b ? "NAV1>NAV2: 1 better"
                             : "NAV2>=NAV1: 2 better");
            report_add("Result: %s", a > b ? "NAV1 BETTER" : "NAV2 BETTER");
        }

        if (!report_show()) return;
    }
}

/* 15. Value engineering: value coefficient table (<=5 parts) */
void value(void)
{
    for (;;) {
        double n;
        if (!input_number("parts N<=5", &n)) return;
        int parts = (int)n;
        if (parts < 1 || parts > 5) {
            report_begin();
            report_add("N must be 1..5");
            if (!report_show()) return;
            continue;
        }

        double f[5], c[5], sf = 0.0, sc = 0.0;
        for (int p = 0; p < parts; p++) {
            char prompt[24];
            snprintf(prompt, sizeof(prompt), "F score p=%d", p + 1);
            if (!input_number(prompt, &f[p])) return;
            snprintf(prompt, sizeof(prompt), "Cost p=%d", p + 1);
            if (!input_number(prompt, &c[p])) return;
            sf += f[p];
            sc += c[p];
        }

        report_begin();
        report_add("Value Engineering");
        report_add("Given: parts=%d", parts);
        report_add("SUM F=%.2f SUM C=%.2f", sf, sc);
        report_add("TABLE: p FI CI VI");

        for (int p = 0; p < parts; p++) {
            double fi = f[p] / sf;
            double ci = c[p] / sc;
            double vi = fi / ci;
            report_add("%d %.3f %.3f %.3f", p + 1, fi, ci, vi);
            report_add(vi < 1.0 ? "VI<1 improve" : "VI>=1 ok");
        }

        double tc;
        if (!input_number("TC target (0=skip)", &tc)) return;
        if (tc > 0.0) {
            report_add("Target cost: TC=%.2f", tc);
            report_add("TABLE: p target Ci");
            for (int p = 0; p < parts; p++) {
                double ti = f[p] / sf * tc;
                report_add("%d Ci=%.2f", p + 1, ti);
            }
        }
        report_add("Result: see table");

        if (!report_show()) return;
    }
}

/* 16. Depreciation: straight-line / sum-of-years / double declining */
void deprec(void)
{
    for (;;) {
        double mode;
        if (!input_number("1=SL 2=SYD 3=DDB", &mode)) return;

        double p, s, n;
        if (!input_number("P cost", &p)) return;
        if (!input_number("S salvage", &s)) return;
        if (!input_number("N life", &n)) return;

        report_begin();
        report_add("Depreciation");
        report_add("Given: P=%.2f S=%.2f N=%.0f", p, s, n);

        if (mode >= 3.0) {
            /* double declining balance, last two years straight line */
            double t;
            if (!input_number("t year", &t)) return;
            double bv = p;
            double d = 0.0;
            for (int k = 1; k <= (int)t; k++) {
                if (k >= (int)n - 1)
                    d = (bv - s) / 2.0;
                else
                    d = bv * 2.0 / n;
                bv -= d;
            }
            report_add("Step: Dt=2/N*BV (last 2 SL)");
            report_add("r=2/N=%.4f", 2.0 / n);
            report_add("Dt=%.2f", d);
            report_add("BV end=%.2f", bv);
            report_add("Result: Dt=%.2f BV=%.2f", d, bv);
        }
        else if (mode >= 2.0) {
            /* sum of years digits */
            double t;
            if (!input_number("t year", &t)) return;
            double d = (p - s) * (n - t + 1.0) / (n * (n + 1.0) / 2.0);
            report_add("Step: Dt=(P-S)(N-t+1)/");
            report_add("[N(N+1)/2]");
            report_add("=(%.2f-%.2f)(%.0f-%.0f+1)", p, s, n, t);
            report_add("/%.2f", n * (n + 1.0) / 2.0);
            report_add("Dt=%.2f", d);
            report_add("Result: Dt=%.2f", d);
        }
        else {
            double d = (p - s) / n;
            report_add("Step: D=(P-S)/N");
            report_add("=(%.2f-%.2f)/%.0f", p, s, n);
            report_add("D=%.2f", d);
            report_add("r=1/N=%.4f%%", 100.0 / n);
            report_add("Result: D=%.2f", d);
        }

        if (!report_show()) return;
    }
}
