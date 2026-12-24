/* Chapter 3: ground deformation */
#include <stdio.h>
#include <math.h>
#include "ui.h"
#include "programs.h"

/* 8. Compressibility indices: a, Es, Cc, with compressibility class */
void comprs(void)
{
    for (;;) {
        double e1, e2, p1, p2;
        if (!input_number("Void ratio e1", &e1)) return;
        if (!input_number("Void ratio e2", &e2)) return;
        if (!input_number("Pressure p1 MPa", &p1)) return;
        if (!input_number("Pressure p2 MPa", &p2)) return;

        if (p1 == p2) {
            show_title("Error: p1=p2");
            if (!wait_repeat_or_menu()) return;
            continue;
        }

        double a = (e1 - e2) / (p2 - p1);
        double Es = (1.0 + e1) / a;
        double Cc = (e1 - e2) / log10(p2 / p1);

        const char *cls;
        if (a < 0.1)      cls = "low (low compr.)";
        else if (a < 0.5) cls = "medium";
        else              cls = "high";

        report_begin();
        report_add("Compressibility");
        report_add("Given:");
        report_add("e1=%.3f  e2=%.3f", e1, e2);
        report_add("p1=%.2f  p2=%.2f", p1, p2);

        report_add("Step 1: Coefficient a");
        report_add("a=(e1-e2)/(p2-p1)");
        report_add("=(%.3f-%.3f)/(%.2f-%.2f)", e1, e2, p2, p1);
        report_add("=%.3f 1/MPa", a);

        report_add("Step 2: Modulus Es");
        report_add("Es=(1+e1)/a");
        report_add("=(1+%.3f)/%.3f", e1, a);
        report_add("=%.2f MPa", Es);

        report_add("Step 3: Index Cc");
        report_add("Cc=(e1-e2)/lg(p2/p1)");
        report_add("=%.3f/lg(%.3f)", e1 - e2, p2 / p1);
        report_add("=%.3f", Cc);

        report_add("Step 4: Class (a1-2)");
        report_add("a=%.3f -> %s", a, cls);
        report_add("Result: %s", cls);

        if (!report_show()) return;
    }
}

/* 9. Settlement: layered / norm (psi) / over-consolidation (Ce/Cc) */
void settle(void)
{
    for (;;) {
        double mode;
        if (!input_number("1=Es 2=ae 3=nm 4=OC", &mode)) return;

        report_begin();

        if (mode >= 4.0) {
            /* Over-consolidation settlement (Ce/Cc) */
            double H, e0, Ce, Cc, pc, s0, ds;
            if (!input_number("Thickness H m", &H)) return;
            if (!input_number("Void ratio e0", &e0)) return;
            if (!input_number("Recomp. Ce", &Ce)) return;
            if (!input_number("Comp. Cc", &Cc)) return;
            if (!input_number("Preconsol pc", &pc)) return;
            if (!input_number("Stress s0", &s0)) return;
            if (!input_number("Stress inc ds", &ds)) return;

            if (s0 <= 0.0 || ds <= 0.0) {
                show_title("Error: s0,ds>0");
                if (!wait_repeat_or_menu()) return;
                continue;
            }

            double S;
            report_add("Settlement (OC)");
            report_add("Given:");
            report_add("H=%.2f e0=%.3f", H, e0);
            report_add("Ce=%.3f Cc=%.3f", Ce, Cc);
            report_add("pc=%.1f s0=%.1f", pc, s0);
            report_add("ds=%.1f", ds);

            report_add("Step 1: Case");
            if (s0 + ds <= pc) {
                report_add("s0+ds<=pc -> recomp");
                report_add("Step 2: S=H/(1+e0)*Ce");
                report_add("*lg((s0+ds)/s0)");
                S = H / (1.0 + e0) * Ce * log10((s0 + ds) / s0);
                report_add("=%.2f/(1+%.3f)*%.3f", H, e0, Ce);
                report_add("*lg(%.3f)", (s0 + ds) / s0);
            }
            else if (s0 >= pc) {
                report_add("s0>=pc -> normal");
                report_add("Step 2: S=H/(1+e0)*Cc");
                report_add("*lg((s0+ds)/s0)");
                S = H / (1.0 + e0) * Cc * log10((s0 + ds) / s0);
                report_add("=%.2f/(1+%.3f)*%.3f", H, e0, Cc);
                report_add("*lg(%.3f)", (s0 + ds) / s0);
            }
            else {
                report_add("s0<pc<s0+ds -> split");
                report_add("Step 2: S=H/(1+e0)*[");
                report_add("Ce*lg(pc/s0)");
                report_add("+Cc*lg((s0+ds)/pc)]");
                S = H / (1.0 + e0) * (Ce * log10(pc / s0)
                        + Cc * log10((s0 + ds) / pc));
                report_add("=%.2f/(1+%.3f)*[...]", H, e0);
            }

            report_add("=%.4f m", S);
            report_add("=%.2f mm", S * 1000.0);
            report_add("Result: S=%.2f mm", S * 1000.0);
        }
        else if (mode >= 3.0) {
            /* Norm method (spec) with empirical coefficient */
            double ps, N;
            if (!input_number("Coefficient ps", &ps)) return;
            if (!input_number("Layers N", &N)) return;
            int n = (int)N;
            if (n < 1) n = 1;
            if (n > 20) n = 20;

            report_add("Settlement (norm)");
            report_add("Given: ps=%.2f N=%d", ps, n);
            report_add("Step 1: Si=dp*h/Es");

            double S = 0.0;
            for (int i = 0; i < n; i++) {
                char pr[16];
                double h, dp, Es;
                snprintf(pr, sizeof pr, "Layer %d h", i + 1);
                if (!input_number(pr, &h)) return;
                snprintf(pr, sizeof pr, "Layer %d dp", i + 1);
                if (!input_number(pr, &dp)) return;
                snprintf(pr, sizeof pr, "Layer %d Es", i + 1);
                if (!input_number(pr, &Es)) return;
                double si = dp * h / Es;
                S += si;
                report_add("S%d=%.1f*%.2f/%.1f=%.3f",
                           i + 1, dp, h, Es, si);
            }

            report_add("Step 2: S=ps*Sum");
            report_add("=%.2f*%.4f", ps, S);
            S *= ps;
            report_add("=%.2f mm", S);
            report_add("Result: S=%.2f mm", S);
        }
        else {
            /* modes 1,2: layered Es or a,e (h m, dp kPa, Es MPa) */
            double N;
            if (!input_number("Layers N", &N)) return;
            int n = (int)N;
            if (n < 1) n = 1;
            if (n > 20) n = 20;

            double h[20], Dp[20], Es[20], aa[20], e1[20];
            for (int i = 0; i < n; i++) {
                char pr[16];
                snprintf(pr, sizeof pr, "Layer %d h", i + 1);
                if (!input_number(pr, &h[i])) return;
                snprintf(pr, sizeof pr, "Layer %d dp", i + 1);
                if (!input_number(pr, &Dp[i])) return;
                if (mode >= 2.0) {
                    snprintf(pr, sizeof pr, "Layer %d a", i + 1);
                    if (!input_number(pr, &aa[i])) return;
                    snprintf(pr, sizeof pr, "Layer %d e1", i + 1);
                    if (!input_number(pr, &e1[i])) return;
                }
                else {
                    snprintf(pr, sizeof pr, "Layer %d Es", i + 1);
                    if (!input_number(pr, &Es[i])) return;
                }
            }

            report_add("Settlement (layered)");
            report_add("Given: %d layers", n);
            if (mode >= 2.0)
                report_add("Step 1: Si=a*dp*h/(1+e)");
            else
                report_add("Step 1: Si=dp*h/Es");

            double S = 0.0;
            for (int i = 0; i < n; i++) {
                double Si;
                if (mode >= 2.0) {
                    Si = aa[i] * Dp[i] * h[i] / (1.0 + e1[i]);
                    report_add("S%d=%.3f*%.1f*%.2f/(1+%.3f)",
                               i + 1, aa[i], Dp[i], h[i], e1[i]);
                }
                else {
                    Si = Dp[i] * h[i] / Es[i];
                    report_add("S%d=%.1f*%.2f/%.1f",
                               i + 1, Dp[i], h[i], Es[i]);
                }
                report_add("=%.2f mm", Si);
                S += Si;
            }

            report_add("Step 2: Total");
            report_add("S=Sum Si=%.2f mm", S);
            report_add("Result: S=%.2f mm", S);
        }

        if (!report_show()) return;
    }
}
