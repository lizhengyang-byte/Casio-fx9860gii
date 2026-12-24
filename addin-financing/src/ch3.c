/* Chapter 3: uncertainty analysis (break-even, sensitivity) */
#include <math.h>
#include "ui.h"
#include "programs.h"

/* 11. Break-even analysis */
void breakvn(void)
{
    for (;;) {
        double cf, p, cv, qc;
        if (!input_number("Cf fixed cost", &cf)) return;
        if (!input_number("P price/unit", &p)) return;
        if (!input_number("Cv var/unit", &cv)) return;
        if (!input_number("Qc design qty", &qc)) return;

        report_begin();
        report_add("Break-Even");
        report_add("Given: Cf=%.2f P=%.2f", cf, p);
        report_add("Cv=%.2f Qc=%.2f", cv, qc);

        if (p <= cv) {
            report_add("Error: P<=Cv invalid");
            if (!report_show()) return;
            continue;
        }

        double q = cf / (p - cv);
        double bep = q / qc * 100.0;
        double safe = 100.0 - bep;

        report_add("Step 1: Q*=Cf/(P-Cv)");
        report_add("=%.2f/(%.2f-%.2f)", cf, p, cv);
        report_add("Q*=%.2f", q);
        report_add("Step 2: BEP%=Q*/Qc");
        report_add("=%.2f/%.2f", q, qc);
        report_add("BEP=%.2f%%", bep);
        report_add("Step 3: Safety=1-BEP");
        report_add("=%.2f%%", safe);
        report_add("Result: Q*=%.2f BEP=%.2f%%", q, bep);

        if (!report_show()) return;
    }
}

/* 12. Single-factor sensitivity */
void sensit(void)
{
    for (;;) {
        double npv0, npv1, x;
        if (!input_number("NPV0 base", &npv0)) return;
        if (!input_number("NPV1 changed", &npv1)) return;
        if (!input_number("x change (dec)", &x)) return;

        double dA = (npv1 - npv0) / npv0;
        double saf = dA / x;
        double abs_saf = fabs(saf);

        report_begin();
        report_add("Sensitivity");
        report_add("Given: NPV0=%.2f NPV1=%.2f", npv0, npv1);
        report_add("x=%.4f", x);
        report_add("Step 1: dA/A=(NPV1-NPV0)/NPV0");
        report_add("=%.2f/%.2f", npv1 - npv0, npv0);
        report_add("dA/A=%.4f", dA);
        report_add("Step 2: SAF=(dA/A)/(dF/F)");
        report_add("=%.4f/%.4f", dA, x);
        report_add("SAF=%.4f", saf);
        report_add("|SAF|=%.4f", abs_saf);
        report_add("Bigger |SAF|: more sensitive");
        report_add("Result: SAF=%.4f", saf);

        if (!report_show()) return;
    }
}
