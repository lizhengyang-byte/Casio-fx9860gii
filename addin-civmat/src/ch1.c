/* Aggregates and basic material properties (finemod/matprop/aggrade) */
#include <math.h>
#include <stdio.h>
#include "ui.h"
#include "programs.h"

/* 1. Sand fineness modulus GB/T 14684, full sieve table */
void finemod(void)
{
    static const double sieve[6] = { 4.75, 2.36, 1.18, 0.60, 0.30, 0.15 };

    for (;;) {
        double m0, m[6], pan;
        if (!input_number("M0 specimen (g)", &m0)) return;
        for (int i = 0; i < 6; i++) {
            char prompt[24];
            snprintf(prompt, sizeof(prompt), "m%.2f (g)", sieve[i]);
            if (!input_number(prompt, &m[i])) return;
        }
        if (!input_number("m pan (g)", &pan)) return;

        double sum = pan;
        for (int i = 0; i < 6; i++) sum += m[i];
        if (m0 <= 0.0 || sum <= 0.0) {
            report_begin();
            report_add("Error: M0 or sum = 0");
            if (!report_show()) return;
            continue;
        }

        double a[6], A[6], cum = 0.0;
        for (int i = 0; i < 6; i++) {
            a[i] = m[i] / m0 * 100.0;
            cum += a[i];
            A[i] = cum;
        }
        double loss = fabs((m0 - sum) / m0 * 100.0);
        double num = A[1] + A[2] + A[3] + A[4] + A[5] - 5.0 * A[0];
        double mx = num / (100.0 - A[0]);

        report_begin();
        report_add("Sand Fineness GB/T14684");
        report_add("Given: M0=%.1f g", m0);
        report_add("TABLE: sieve a% A% P%");
        for (int i = 0; i < 6; i++)
            report_add("%.2f a=%.1f A=%.1f P=%.1f",
                       sieve[i], a[i], A[i], 100.0 - A[i]);

        report_add("Step05: L=(M0-SUM)/M0*100");
        report_add("=%.1f%% %s", loss,
                   loss <= 1.0 ? "LOSS<=1% OK" : "LOSS>1% RECHECK");

        report_add("Step06: Mx=(A2.36+A1.18+");
        report_add("A0.6+A0.3+A0.15-5*A4.75)");
        report_add("/(100-A4.75)");
        report_add("=%.1f/%.1f", num, 100.0 - A[0]);
        report_add("Mx=%.2f", mx);

        const char *cls;
        if (mx >= 3.1)       cls = "coarse sand";
        else if (mx >= 2.3)  cls = "medium sand";
        else if (mx >= 1.6)  cls = "fine sand";
        else if (mx >= 0.7)  cls = "very fine sand";
        else                 cls = "abnormal";
        report_add("Class: %s", cls);

        double m2[6];
        for (int i = 0; i < 6; i++) {
            char prompt[24];
            snprintf(prompt, sizeof(prompt), "m%.2f (2nd)", sieve[i]);
            if (!input_number(prompt, &m2[i])) return;
        }
        double sum2 = 0.0, a2[6], A2[6], cum2 = 0.0;
        for (int i = 0; i < 6; i++) sum2 += m2[i];
        if (sum2 > 0.0) {
            for (int i = 0; i < 6; i++) {
                a2[i] = m2[i] / m0 * 100.0;
                cum2 += a2[i];
                A2[i] = cum2;
            }
            double mx2 = (A2[1] + A2[2] + A2[3] + A2[4] + A2[5]
                          - 5.0 * A2[0]) / (100.0 - A2[0]);
            double avg = (mx + mx2) / 2.0;
            double diff = fabs(mx - mx2);
            report_add("Step07: parallel test");
            report_add("Mx2=%.2f", mx2);
            report_add("avg=%.2f diff=%.2f", avg, diff);
            report_add(diff <= 0.2 ? "diff<=0.2 OK"
                                   : "diff>0.2 RETEST");
        }
        report_add("Result: Mx=%.2f %s", mx, cls);

        if (!report_show()) return;
    }
}

/* 3. Material property conversion: density/porosity/absorption */
void matprop(void)
{
    for (;;) {
        double mode;
        if (!input_number("1=dens 2=abs 3=w", &mode)) return;

        report_begin();
        report_add("Material Properties");
        if (mode >= 3.0) {
            double mw, md;
            if (!input_number("m wet (g)", &mw)) return;
            if (!input_number("m dry (g)", &md)) return;
            double w = (mw - md) / md * 100.0;
            report_add("Given: mw=%.1f md=%.1f", mw, md);
            report_add("Step01: W=(mw-md)/md*100");
            report_add("=(%.1f-%.1f)/%.1f", mw, md, md);
            report_add("W=%.1f%%", w);
            report_add("Result: W=%.1f%%", w);
        }
        else if (mode >= 2.0) {
            double md, mw, rho0, fs, fd;
            if (!input_number("m dry (g)", &md)) return;
            if (!input_number("m wet (g)", &mw)) return;
            if (!input_number("rho0 (g/cm3)", &rho0)) return;
            if (!input_number("f sat (MPa)", &fs)) return;
            if (!input_number("f dry (MPa)", &fd)) return;
            double wm = (mw - md) / md * 100.0;
            double wv = wm / 100.0 * rho0;
            double kp = fs / fd;
            report_add("Given: md=%.1f mw=%.1f", md, mw);
            report_add("Step01: Wm=(mw-md)/md*100");
            report_add("=%.1f%%", wm);
            report_add("Step02: Wv=Wm*rho0");
            report_add("=%.1f*%.2f=%.1f%%", wm / 100.0, rho0, wv);
            report_add("Step03: Kp=f_sat/f_dry");
            report_add("=%.1f/%.1f=%.2f", fs, fd, kp);
            report_add(kp > 0.85 ? "Kp>0.85 water-resist"
                                 : "Kp<=0.85 not resist");
            report_add("Result: Wm=%.1f%% Kp=%.2f", wm, kp);
        }
        else {
            double m, v, v0, mp, vp;
            if (!input_number("m dry (g)", &m)) return;
            if (!input_number("V solid (cm3)", &v)) return;
            if (!input_number("V0 natural (cm3)", &v0)) return;
            if (!input_number("m' pile (g)", &mp)) return;
            if (!input_number("V0' pile (cm3)", &vp)) return;
            double rho = m / v;
            double rho0 = m / v0;
            double rhop = mp / vp;
            double p = (1.0 - rho0 / rho) * 100.0;
            double pp = (1.0 - rhop / rho0) * 100.0;
            report_add("Given: m=%.1f V=%.1f", m, v);
            report_add("V0=%.1f m'=%.1f V0'=%.1f", v0, mp, vp);
            report_add("Step01: rho=m/V=%.2f", rho);
            report_add("Step02: rho0=m/V0=%.2f", rho0);
            report_add("Step03: rho0'=m'/V0'=%.2f", rhop);
            report_add("Step04: P=(1-rho0/rho)*100");
            report_add("=%.1f%%", p);
            report_add("Step05: P'=(1-rho0'/rho0)");
            report_add("*100=%.1f%%", pp);
            report_add("Result: rho=%.2f rho0=%.2f", rho, rho0);
            report_add("P=%.1f%% P'=%.1f%%", p, pp);
        }

        if (!report_show()) return;
    }
}

/* 11. Aggregate grading: retained conversion or zone II check */
void aggrade(void)
{
    static const double sieve[6] = { 4.75, 2.36, 1.18, 0.60, 0.30, 0.15 };
    static const double lo[6] = { 0, 0, 10, 41, 70, 90 };
    static const double hi[6] = { 10, 25, 50, 70, 92, 100 };

    for (;;) {
        double mode;
        if (!input_number("1=cum 2=zone II", &mode)) return;

        report_begin();
        report_add("Aggregate Grading");
        if (mode >= 2.0) {
            double A[6];
            for (int i = 0; i < 6; i++) {
                char prompt[24];
                snprintf(prompt, sizeof(prompt), "A%.2f %%", sieve[i]);
                if (!input_number(prompt, &A[i])) return;
            }
            report_add("TABLE: sieve A% zone II");
            int ok = 1;
            for (int i = 0; i < 6; i++) {
                int in = (A[i] >= lo[i] && A[i] <= hi[i]);
                if (!in) ok = 0;
                report_add("%.2f A=%.1f %s", sieve[i], A[i],
                           in ? "OK" : "OUT");
            }
            report_add("Result: %s", ok ? "ZONE II PASS"
                                        : "ZONE II FAIL");
        }
        else {
            double a[6], A[6], cum = 0.0;
            for (int i = 0; i < 6; i++) {
                char prompt[24];
                snprintf(prompt, sizeof(prompt), "a%.2f %%", sieve[i]);
                if (!input_number(prompt, &a[i])) return;
                cum += a[i];
                A[i] = cum;
            }
            report_add("TABLE: sieve a% A%");
            for (int i = 0; i < 6; i++)
                report_add("%.2f a=%.1f A=%.1f", sieve[i], a[i], A[i]);
            report_add("Result: see table");
        }

        if (!report_show()) return;
    }
}
