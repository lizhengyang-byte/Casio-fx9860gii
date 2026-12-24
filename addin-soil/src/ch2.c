/* Chapter 2: stresses in the ground */
#include <stdio.h>
#include <math.h>
#include "ui.h"
#include "programs.h"

/* 5. Self-weight stress of layered soil (total, or with groundwater) */
void selfwt(void)
{
    for (;;) {
        double mode;
        if (!input_number("1=total 2=water", &mode)) return;
        double N;
        if (!input_number("Layers N", &N)) return;
        int n = (int)N;
        if (n < 1) n = 1;
        if (n > 20) n = 20;

        double gamma[20], h[20];
        for (int i = 0; i < n; i++) {
            char pr[16];
            snprintf(pr, sizeof pr, "Layer %d g", i + 1);
            if (!input_number(pr, &gamma[i])) return;
            snprintf(pr, sizeof pr, "Layer %d h", i + 1);
            if (!input_number(pr, &h[i])) return;
        }

        double hw = 0.0;
        if (mode >= 2.0) {
            if (!input_number("Water depth hw", &hw)) return;
        }

        report_begin();
        report_add("Self-Weight Stress");

        if (mode >= 2.0) {
            report_add("Given: %d layers", n);
            report_add("hw=%.2f  gw=10", hw);
            report_add("Step 1: Formulas");
            report_add("u=gw*(z-hw), s'=s-u");

            double S = 0.0, z = 0.0, se_bottom = 0.0;
            for (int i = 0; i < n; i++) {
                S += gamma[i] * h[i];
                z += h[i];
                double u = (z > hw) ? 10.0 * (z - hw) : 0.0;
                double se = S - u;
                se_bottom = se;
                report_add("L%d g=%.1f h=%.2f", i + 1, gamma[i], h[i]);
                report_add("z=%.2f s=%.2f u=%.2f s'=%.2f", z, S, u, se);
            }
            report_add("Result:");
            report_add("s'(bottom)=%.2f kPa", se_bottom);
        }
        else {
            report_add("Given: %d layers", n);
            report_add("Step 1: si=gi*hi");
            double S = 0.0;
            for (int i = 0; i < n; i++) {
                double gi = gamma[i] * h[i];
                S += gi;
                report_add("s%d=%.1f*%.2f=%.2f", i + 1, gamma[i], h[i], gi);
            }
            report_add("Step 2: Total");
            report_add("scz=Sum si");
            report_add("=%.2f kPa", S);
            report_add("Result: scz=%.2f kPa", S);
        }

        if (!report_show()) return;
    }
}

/* 6. Base pressure: centric / eccentric load */
void baseprs(void)
{
    for (;;) {
        double mode;
        if (!input_number("1=center 2=ecc", &mode)) return;

        double F, G, A;
        if (!input_number("Load F", &F)) return;
        if (!input_number("Footing wt G", &G)) return;
        if (!input_number("Area A", &A)) return;
        double p = (F + G) / A;

        report_begin();
        report_add("Base Pressure");
        report_add("Given:");
        report_add("F=%.1f  G=%.1f", F, G);
        report_add("A=%.2f", A);

        int st = 1;
        report_add("Step %d: Mean pressure p", st++);
        report_add("p=(F+G)/A");
        report_add("=(%.1f+%.1f)/%.2f", F, G, A);
        report_add("=%.2f kPa", p);

        if (mode >= 2.0) {
            double M, b, l;
            if (!input_number("Moment M", &M)) return;
            if (!input_number("Width b", &b)) return;
            if (!input_number("Length l", &l)) return;

            double e = M / (F + G);

            report_add("Step %d: Eccentricity e", st++);
            report_add("e=M/(F+G)");
            report_add("=%.1f/(%.1f+%.1f)", M, F, G);
            report_add("=%.3f m", e);

            report_add("Step %d: Edge pressure", st++);
            if (e <= l / 6.0) {
                double Q = 6.0 * M / (b * l * l);
                report_add("e<=l/6");
                report_add("pmax=p+6M/(b*l^2)");
                report_add("=%.2f+%.2f", p, Q);
                report_add("=%.2f kPa", p + Q);
                report_add("pmin=p-6M/(b*l^2)");
                report_add("=%.2f-%.2f", p, Q);
                report_add("=%.2f kPa", p - Q);
            }
            else {
                double pmax = 2.0 * (F + G) / (3.0 * b * (l / 2.0 - e));
                report_add("e>l/6 redist.");
                report_add("pmax=2(F+G)/(3b(l/2-e))");
                report_add("=2*%.1f/(3*%.2f*%.3f)", F + G, b, l / 2.0 - e);
                report_add("=%.2f kPa", pmax);
                report_add("pmin=0 (no tension)");
            }
        }

        double gamma, d;
        if (!input_number("Unit weight g", &gamma)) return;
        if (!input_number("Depth d", &d)) return;
        double p0 = p - gamma * d;

        report_add("Step %d: Net pressure p0", st++);
        report_add("p0=p-g*d");
        report_add("=%.2f-%.1f*%.2f", p, gamma, d);
        report_add("=%.2f kPa", p0);

        report_add("Result: p0=%.2f kPa", p0);

        if (!report_show()) return;
    }
}

/* 7. Additional stress: Boussinesq / rectangular corner method */
void addstr(void)
{
    for (;;) {
        double mode;
        if (!input_number("1=point 2=crn 3=calc", &mode)) return;

        report_begin();
        report_add("Additional Stress");

        if (mode >= 3.0) {
            double L, B, z, p0;
            if (!input_number("Length L", &L)) return;
            if (!input_number("Width B", &B)) return;
            if (!input_number("Depth z", &z)) return;
            if (!input_number("Pressure p0", &p0)) return;

            if (z <= 0.0 || L <= 0.0 || B <= 0.0) {
                show_title("Error: L,B,z>0");
                if (!wait_repeat_or_menu()) return;
                continue;
            }

            double R = sqrt(L * L + B * B + z * z);
            double ac = (atan(L * B / (z * R))
                       + (L * B * z / R)
                             * (1.0 / (L * L + z * z) + 1.0 / (B * B + z * z)))
                       / (2.0 * PI);
            double sig = ac * p0;

            report_add("Rect corner (calc)");
            report_add("Given:");
            report_add("L=%.2f B=%.2f z=%.2f", L, B, z);
            report_add("p0=%.1f", p0);

            report_add("Step 1: R=sqrt(L2+B2+z2)");
            report_add("=sqrt(%.2f^2+%.2f^2+%.2f^2)", L, B, z);
            report_add("=%.3f m", R);

            report_add("Step 2: Coeff ac");
            report_add("ac=(1/2pi)[atan(LB/zR)");
            report_add("+LBz/R(1/(L2+z2)");
            report_add("+1/(B2+z2))]");
            report_add("=%.4f", ac);

            report_add("Step 3: sz=ac*p0");
            report_add("=%.4f*%.1f", ac, p0);
            report_add("=%.3f kPa", sig);

            report_add("Note: center=4x cor");
            report_add("of half L,B");
            report_add("Result: sz=%.3f kPa", sig);
        }
        else if (mode >= 2.0) {
            double alpha, p0;
            if (!input_number("Coefficient ac", &alpha)) return;
            if (!input_number("Pressure p0", &p0)) return;
            double sig = alpha * p0;

            report_add("Rect corner method");
            report_add("Given:");
            report_add("ac=%.3f  p0=%.1f", alpha, p0);
            report_add("Step 1: sz=ac*p0");
            report_add("=%.3f*%.1f", alpha, p0);
            report_add("=%.3f kPa", sig);
            report_add("Result: sz=%.3f kPa", sig);
        }
        else {
            double P, z, r;
            if (!input_number("Load P", &P)) return;
            if (!input_number("Depth z", &z)) return;
            if (!input_number("Distance r", &r)) return;

            double R = sqrt(r * r + z * z);
            double sig = 3.0 * P * z * z * z
                       / (2.0 * PI * R * R * R * R * R);

            report_add("Boussinesq point load");
            report_add("Given:");
            report_add("P=%.1f z=%.2f r=%.2f", P, z, r);

            report_add("Step 1: R=sqrt(r2+z2)");
            report_add("=sqrt(%.2f^2+%.2f^2)", r, z);
            report_add("=%.3f m", R);

            report_add("Step 2: sz");
            report_add("sz=3P*z^3/(2pi*R^5)");
            report_add("=3*%.1f*%.2f^3", P, z);
            report_add("/(2pi*%.3f^5)", R);
            report_add("=%.3f kPa", sig);
            report_add("Result: sz=%.3f kPa", sig);
        }

        if (!report_show()) return;
    }
}
