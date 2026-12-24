/* Chapter 2: evaluation indicators (NPV/IRR/payback/NAV/NPVR) */
#include <stdio.h>
#include "ui.h"
#include "programs.h"

/* 6. Net present value, with per-year cash-flow table */
void netpv(void)
{
    for (;;) {
        double i, n, I0;
        if (!input_number("i (decimal)", &i)) return;
        if (!input_number("n years (<=20)", &n)) return;
        if (!input_number("I0 invest (0=skip)", &I0)) return;
        int years = (int)n;
        if (years < 1 || years > 20) {
            report_begin();
            report_add("n must be 1..20");
            if (!report_show()) return;
            continue;
        }

        double df = 1.0, sum = 0.0;
        report_begin();
        report_add("Net Present Value");
        report_add("Given: i=%.4f n=%.0f", i, n);
        report_add("I0=%.2f", I0);
        report_add("TABLE: t NCF DF PV SUM");

        for (int t = 1; t <= years; t++) {
            double cf;
            char prompt[24];
            snprintf(prompt, sizeof(prompt), "NCF t=%d", t);
            if (!input_number(prompt, &cf)) return;
            df /= (1.0 + i);
            double pv = cf * df;
            sum += pv;
            report_add("t=%d NCF=%.2f", t, cf);
            report_add("DF=%.4f PV=%.2f SUM=%.2f", df, pv, sum);
        }

        double npv = sum - I0;
        report_add("Step: NPV=SUM-I0");
        report_add("=%.2f-%.2f", sum, I0);
        report_add("NPV=%.2f", npv);
        report_add(npv >= 0.0 ? "NPV>=0  ACCEPT" : "NPV<0  REJECT");
        report_add("Result: %s", npv >= 0.0 ? "ACCEPT" : "REJECT");

        if (!report_show()) return;
    }
}

/* 7. Internal rate of return: linear interpolation or trial NPV */
void irrate(void)
{
    for (;;) {
        double mode;
        if (!input_number("1=interp 2=trial", &mode)) return;

        report_begin();
        if (mode >= 2.0) {
            /* trial: compute NPV at given i (same core as netpv) */
            double i, n, I0;
            if (!input_number("i (decimal)", &i)) return;
            if (!input_number("n years (<=20)", &n)) return;
            if (!input_number("I0 invest (0=skip)", &I0)) return;
            int years = (int)n;
            if (years < 1 || years > 20) {
                report_begin();
                report_add("n must be 1..20");
                if (!report_show()) return;
                continue;
            }

            double df = 1.0, sum = 0.0;
            report_begin();
            report_add("IRR Trial NPV");
            report_add("Given: i=%.4f n=%.0f", i, n);
            report_add("TABLE: t NCF DF PV SUM");
            for (int t = 1; t <= years; t++) {
                double cf;
                char prompt[24];
                snprintf(prompt, sizeof(prompt), "NCF t=%d", t);
                if (!input_number(prompt, &cf)) return;
                df /= (1.0 + i);
                double pv = cf * df;
                sum += pv;
                report_add("t=%d NCF=%.2f", t, cf);
                report_add("DF=%.4f PV=%.2f SUM=%.2f", df, pv, sum);
            }
            double npv = sum - I0;
            report_add("NPV=%.2f", npv);
            report_add(npv >= 0.0 ? "NPV>=0: i too low"
                                  : "NPV<0: i too high");
            report_add("Result: NPV=%.2f", npv);
        }
        else {
            double i1, npv1, i2, npv2, ic;
            if (!input_number("i1", &i1)) return;
            if (!input_number("NPV1>0", &npv1)) return;
            if (!input_number("i2", &i2)) return;
            if (!input_number("NPV2<0", &npv2)) return;
            if (!input_number("ic benchmark", &ic)) return;

            double irr = i1 + (i2 - i1) * npv1 / (npv1 - npv2);
            report_add("Internal IRR (interp)");
            report_add("Given: i1=%.4f NPV1=%.2f", i1, npv1);
            report_add("i2=%.4f NPV2=%.2f", i2, npv2);
            report_add("Step: IRR=i1+NPV1(i2-i1)");
            report_add("/(NPV1-NPV2)");
            report_add("=%.4f+%.2f*%.4f/%.2f",
                       i1, npv1, i2 - i1, npv1 - npv2);
            report_add("IRR=%.6f", irr);
            report_add("=%.4f%%", irr * 100.0);
            report_add("ic=%.4f", ic);
            report_add(irr >= ic ? "IRR>=ic  ACCEPT" : "IRR<ic  REJECT");
            report_add("Result: %s", irr >= ic ? "ACCEPT" : "REJECT");
        }

        if (!report_show()) return;
    }
}

/* 8. Payback period: static or dynamic, with yearly table */
void payback(void)
{
    for (;;) {
        double mode;
        if (!input_number("1=static 2=dyn", &mode)) return;

        double I0, n;
        if (!input_number("I0 invest", &I0)) return;
        if (!input_number("n years (<=20)", &n)) return;
        double i = 0.0;
        if (mode >= 2.0) {
            if (!input_number("i (decimal)", &i)) return;
        }
        int years = (int)n;
        if (years < 1 || years > 20) {
            report_begin();
            report_add("n must be 1..20");
            if (!report_show()) return;
            continue;
        }

        double sum = 0.0, df = 1.0;
        int found = 0;
        double pt = 0.0;

        report_begin();
        report_add(mode >= 2.0 ? "Payback (dynamic)"
                               : "Payback (static)");
        report_add("Given: I0=%.2f n=%.0f", I0, n);
        if (mode >= 2.0)
            report_add("i=%.4f", i);
        report_add("TABLE: t NCF SUM");

        for (int t = 1; t <= years; t++) {
            double cf;
            char prompt[24];
            snprintf(prompt, sizeof(prompt), "NCF t=%d", t);
            if (!input_number(prompt, &cf)) return;
            double flow = cf;
            if (mode >= 2.0) {
                df /= (1.0 + i);
                flow = cf * df;
            }
            double prev = sum;
            sum += flow;
            if (!found && sum >= 0.0 && flow > 0.0) {
                pt = (t - 1) + (-prev) / flow;
                found = 1;
            }
            if (mode >= 2.0)
                report_add("t=%d NCF=%.2f DF=%.4f", t, cf, df);
            else
                report_add("t=%d NCF=%.2f", t, cf);
            report_add("SUM=%.2f", sum);
        }

        if (found) {
            report_add("Step: PT=(T-1)+|-SUM|/NCF");
            report_add("PT=%.2f years", pt);
            report_add("Result: PT=%.2f", pt);
        }
        else {
            report_add("Result: NOT RECOVERED");
        }

        if (!report_show()) return;
    }
}

/* 9. Net annual value / annual cost */
void netav(void)
{
    for (;;) {
        double mode;
        if (!input_number("1=NAV 2=AC", &mode)) return;

        double i, n;
        if (!input_number("i (decimal)", &i)) return;
        if (!input_number("n years", &n)) return;

        double d = 1.0;
        /* (1+i)^n computed by loop (n <= 99 assumed) */
        for (int t = 0; t < (int)n; t++)
            d *= (1.0 + i);
        double ap = i * d / (d - 1.0);

        report_begin();
        report_add("Net Annual Value");
        report_add("Given: i=%.4f n=%.0f", i, n);
        report_add("(A/P)=%.4f", ap);

        if (mode >= 2.0) {
            double pc, oc;
            if (!input_number("PC present cost", &pc)) return;
            if (!input_number("oper. cost/yr", &oc)) return;
            double ac = pc * ap + oc;
            report_add("Step: AC=PC(A/P)+C");
            report_add("=%.2f*%.4f+%.2f", pc, ap, oc);
            report_add("AC=%.2f", ac);
            report_add("Result: AC=%.2f", ac);
        }
        else {
            double npv;
            if (!input_number("NPV (from NPV pgm)", &npv)) return;
            double nav = npv * ap;
            report_add("Step: NAV=NPV(A/P)");
            report_add("=%.2f*%.4f", npv, ap);
            report_add("NAV=%.2f", nav);
            report_add(nav >= 0.0 ? "NAV>=0  ACCEPT" : "NAV<0  REJECT");
            report_add("Result: %s", nav >= 0.0 ? "ACCEPT" : "REJECT");
        }

        if (!report_show()) return;
    }
}

/* 10. Net present value rate */
void npvr(void)
{
    for (;;) {
        double npv, ip;
        if (!input_number("NPV", &npv)) return;
        if (!input_number("Ip invest PV", &ip)) return;

        double r = npv / ip;
        report_begin();
        report_add("NPV Rate");
        report_add("Given: NPV=%.2f Ip=%.2f", npv, ip);
        report_add("Step: NPVR=NPV/Ip");
        report_add("=%.2f/%.2f", npv, ip);
        report_add("NPVR=%.4f", r);
        report_add(r >= 0.0 ? "NPVR>=0  ACCEPT" : "NPVR<0  REJECT");
        report_add("Result: %s", r >= 0.0 ? "ACCEPT" : "REJECT");

        if (!report_show()) return;
    }
}
