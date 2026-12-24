/* Asphalt content and concrete alkali (asphalt/alkali) */
#include "ui.h"
#include "programs.h"

/* 13. Asphalt content: oil-stone ratio <-> asphalt content */
void asphalt(void)
{
    for (;;) {
        double mode;
        if (!input_number("1=Pb 2=pa 3=agg", &mode)) return;

        report_begin();
        report_add("Asphalt Content");
        if (mode >= 3.0) {
            double a, b, c;
            if (!input_number("m powder", &a)) return;
            if (!input_number("m sand", &b)) return;
            if (!input_number("m gravel", &c)) return;
            double s = a + b + c;
            report_add("Given: powder=%.0f", a);
            report_add("sand=%.0f gravel=%.0f", b, c);
            report_add("Step01: SUM=%.0f", s);
            report_add("TABLE: powder %.1f%%", a / s * 100.0);
            report_add("sand %.1f%%", b / s * 100.0);
            report_add("gravel %.1f%%", c / s * 100.0);
            report_add("Result: see table");
        }
        else if (mode >= 2.0) {
            double pb;
            if (!input_number("Pb asphalt %", &pb)) return;
            double pa = pb / (100.0 - pb) * 100.0;
            report_add("Given: Pb=%.1f%%", pb);
            report_add("Step01: pa=Pb/(100-Pb)*100");
            report_add("=%.1f/(%.1f)*100", pb, 100.0 - pb);
            report_add("pa=%.1f%%", pa);
            report_add("Result: pa=%.1f%%", pa);
        }
        else {
            double pa;
            if (!input_number("pa oil-stone %", &pa)) return;
            double pb = pa / (100.0 + pa) * 100.0;
            report_add("Given: pa=%.1f%%", pa);
            report_add("Step01: Pb=pa/(100+pa)*100");
            report_add("=%.1f/(%.1f)*100", pa, 100.0 + pa);
            report_add("Pb=%.1f%%", pb);
            report_add("Result: Pb=%.1f%%", pb);
        }

        if (!report_show()) return;
    }
}

/* 15. Concrete total alkali content (<=3.0 kg/m3) */
void alkali(void)
{
    for (;;) {
        double mc, ac, mf, af, ma, aa;
        if (!input_number("Mc cement kg", &mc)) return;
        if (!input_number("AC alkali %", &ac)) return;
        if (!input_number("Mf add kg (0=skip)", &mf)) return;
        if (!input_number("AF alkali %", &af)) return;
        if (!input_number("Ma agent kg (0=skip)", &ma)) return;
        if (!input_number("AA alkali %", &aa)) return;

        double total = mc * ac / 100.0
                     + mf * af / 200.0
                     + ma * aa / 200.0;

        report_begin();
        report_add("Alkali Content");
        report_add("Given: Mc=%.0f AC=%.2f%%", mc, ac);
        report_add("Mf=%.0f Ma=%.0f", mf, ma);
        report_add("Step01: A=Mc*AC/100+");
        report_add("Mf*AF/200+Ma*AA/200");
        report_add("=%.2f+%.2f+%.2f", mc * ac / 100.0,
                   mf * af / 200.0, ma * aa / 200.0);
        report_add("A=%.2f kg/m3", total);
        report_add(total <= 3.0 ? "A<=3.0 OK" : "A>3.0 OVER");
        report_add("Result: A=%.2f kg/m3", total);

        if (!report_show()) return;
    }
}
