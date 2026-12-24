/* Steel, brick and stone (rebar/brick/stone/steelwt) */
#include "ui.h"
#include "programs.h"

/* 9. Rebar tensile properties GB/T 228.1 */
void rebar(void)
{
    for (;;) {
        double fy, fm, s0, l0, l1;
        if (!input_number("Fy yield kN", &fy)) return;
        if (!input_number("Fm max kN", &fm)) return;
        if (!input_number("S0 mm^2", &s0)) return;
        if (!input_number("L0 mm", &l0)) return;
        if (!input_number("L1 mm", &l1)) return;

        double rel = fy / s0 * 1000.0;
        double rm = fm / s0 * 1000.0;
        double a = (l1 - l0) / l0 * 100.0;
        double q = rel / rm;
        double sq = rm / rel;

        report_begin();
        report_add("Rebar GB/T228.1");
        report_add("Given: Fy=%.1f Fm=%.1f", fy, fm);
        report_add("S0=%.1f L0=%.0f L1=%.0f", s0, l0, l1);
        report_add("Step01: ReL=Fy/S0*1000");
        report_add("=%.1f/%.1f*1000=%.1f MPa", fy, s0, rel);
        report_add("Step02: Rm=Fm/S0*1000");
        report_add("=%.1f/%.1f*1000=%.1f MPa", fm, s0, rm);
        report_add("Step03: A=(L1-L0)/L0*100");
        report_add("=%.1f%%", a);
        report_add("Step04: ReL/Rm=%.3f", q);
        report_add("Step05: Rm/ReL=%.3f", sq);
        report_add(sq >= 1.25 ? ">=1.25 seismic OK"
                              : "<1.25 seismic FAIL");
        report_add("Result: ReL=%.1f Rm=%.1f A=%.1f%%", rel, rm, a);

        if (!report_show()) return;
    }
}

/* 10. Brick grade GB/T 5101 (simplified avg-min method) */
void brick(void)
{
    for (;;) {
        double favg, fmin, fk;
        if (!input_number("f_avg MPa", &favg)) return;
        if (!input_number("f_min MPa", &fmin)) return;
        if (!input_number("fk grade MPa", &fk)) return;

        double rhs = 0.8 * fk;
        report_begin();
        report_add("Brick Grade GB/T5101");
        report_add("Given: f_avg=%.1f", favg);
        report_add("f_min=%.1f fk=%.1f", fmin, fk);
        report_add("Step01: f_avg>=fk ?");
        report_add(favg >= fk ? "avg OK" : "avg FAIL");
        report_add("Step02: f_min>=0.8*fk");
        report_add("=%.1f>=%.1f %s", fmin, rhs,
                   fmin >= rhs ? "OK" : "FAIL");
        report_add(favg >= fk && fmin >= rhs
                   ? "Result: GRADE PASS" : "Result: GRADE FAIL");

        if (!report_show()) return;
    }
}

/* 12. Stone strength grade MU */
void stone(void)
{
    for (;;) {
        double f;
        if (!input_number("f sat MPa", &f)) return;

        const char *g;
        if (f >= 100.0)      g = "MU100";
        else if (f >= 80.0)  g = "MU80";
        else if (f >= 60.0)  g = "MU60";
        else if (f >= 50.0)  g = "MU50";
        else if (f >= 40.0)  g = "MU40";
        else if (f >= 30.0)  g = "MU30";
        else if (f >= 20.0)  g = "MU20";
        else                 g = "below MU20 FAIL";

        report_begin();
        report_add("Stone Grade");
        report_add("Given: f=%.1f MPa", f);
        report_add("Step01: match MU class");
        report_add("f=%.1f -> %s", f, g);
        report_add("Result: %s", g);

        if (!report_show()) return;
    }
}

/* 14. Steel bar theoretical mass GB 1499.2 */
void steelwt(void)
{
    for (;;) {
        double mode, d;
        if (!input_number("1=per m 2=batch", &mode)) return;
        if (!input_number("d mm", &d)) return;

        double g = 0.00617 * d * d;
        report_begin();
        report_add("Steel Bar Mass");
        report_add("Given: d=%.0f mm", d);
        report_add("Step01: G=0.00617*d^2");
        report_add("=0.00617*%.0f^2=%.3f", d, g);
        report_add("G=%.3f kg/m", g);

        if (mode >= 2.0) {
            double l, n;
            if (!input_number("L m", &l)) return;
            if (!input_number("N bars", &n)) return;
            double w = g * l * n;
            report_add("Step02: W=G*L*N");
            report_add("=%.3f*%.0f*%.0f=%.1f kg", g, l, n, w);
            report_add("Result: W=%.1f kg", w);
        }
        else {
            report_add("Result: G=%.3f kg/m", g);
        }

        if (!report_show()) return;
    }
}
