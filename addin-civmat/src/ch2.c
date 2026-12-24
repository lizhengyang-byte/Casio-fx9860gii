/* Concrete mix design and site correction (mixratio/sitemix/volume) */
#include "ui.h"
#include "programs.h"

/* 2. Concrete mix design JGJ 55: mass/volume method + try-mix adjust */
void mixratio(void)
{
    for (;;) {
        double fcuk, sigma, fcu0, fceg, gc, fce, aa, ab, wb;
        double dmax, slump, mw0, mb0, mmin, bs, mcp, ms, mg;
        int agg;   /* 1=crushed 2=pebble */

        if (!input_number("FCUK MPa", &fcuk)) return;
        report_begin();
        report_add("Concrete Mix JGJ55");

        if (fcuk >= 60.0) {
            fcu0 = 1.15 * fcuk;
            report_add("Step01: fcu0=1.15*%.0f=%.1f", fcuk, fcu0);
        }
        else {
            if (!input_number("sigma (0=auto)", &sigma)) return;
            if (sigma <= 0.0) {
                if (fcuk <= 20.0)      sigma = 4.0;
                else if (fcuk <= 45.0) sigma = 5.0;
                else                   sigma = 6.0;
            }
            fcu0 = fcuk + 1.645 * sigma;
            report_add("Step01: fcu0=%.0f+1.645*%.1f", fcuk, sigma);
            report_add("=%.1f", fcu0);
        }

        if (!input_number("FCEG MPa", &fceg)) return;
        if (!input_number("gc (0=auto)", &gc)) return;
        if (gc <= 0.0) {
            if (fceg == 32.5)      gc = 1.12;
            else if (fceg == 42.5) gc = 1.16;
            else if (fceg == 52.5) gc = 1.10;
            else                   gc = 1.0;
        }
        fce = gc * fceg;
        report_add("Step02: fce=%.2f*%.0f=%.1f", gc, fceg, fce);

        {
            double t;
            if (!input_number("agg 1=cru 2=peb", &t)) return;
            agg = (t >= 2.0) ? 2 : 1;
        }
        if (agg == 1) { aa = 0.53; ab = 0.20; }
        else          { aa = 0.49; ab = 0.13; }
        wb = aa * fce / (fcu0 + aa * ab * fce);
        report_add("Step03: W/B=aa*fce/");
        report_add("(fcu0+aa*ab*fce)");
        report_add("=%.2f*%.1f/(%.1f+%.4f)", aa, fce, fcu0, aa * ab * fce);
        report_add("W/B=%.3f", wb);

        {
            double mx;
            if (!input_number("max W/B (0=none)", &mx)) return;
            if (mx > 0.0 && wb > mx) {
                wb = mx;
                report_add("W/B>max, use max W/B");
                report_add("W/B=%.3f", wb);
            }
        }
        if (wb < 0.4 || wb > 0.8)
            report_add("W/B out of 0.4-0.8!");

        if (!input_number("DMAX mm", &dmax)) return;
        if (!input_number("slump mm", &slump)) return;
        {
            double base = 0.0;
            if (agg == 1) {
                if (dmax == 15.0 || dmax == 16.0) base = 205.0;
                else if (dmax == 20.0)  base = 185.0;
                else if (dmax == 31.5)  base = 175.0;
                else if (dmax == 40.0)  base = 165.0;
            }
            else {
                if (dmax == 10.0)      base = 190.0;
                else if (dmax == 20.0) base = 170.0;
                else if (dmax == 31.5) base = 160.0;
                else if (dmax == 40.0) base = 150.0;
            }
            if (base <= 0.0) {
                report_add("DMAX not in table!");
                report_add("cru 16 20 31.5 40");
                report_add("peb 10 20 31.5 40");
                if (!report_show()) return;
                continue;
            }
            int cls = (slump > 74.0) ? 4 : (slump > 54.0) ? 3
                        : (slump > 34.0) ? 2 : 1;
            double adj = 10.0 * (cls - 1);
            if (agg == 2 && cls == 4) adj -= 5.0;
            mw0 = base + adj;
            report_add("Step04: mw0=base+adj");
            report_add("base=%.0f class=%d adj=%.0f", base, cls, adj);
            report_add("mw0=%.0f", mw0);
        }

        mb0 = mw0 / wb;
        mb0 = (double)(int)(mb0 + 0.5);
        report_add("Step05: mb0=%.0f/%.3f=%.0f", mw0, wb, mb0);
        if (!input_number("mmin (0=250)", &mmin)) return;
        if (mmin <= 0.0) mmin = 250.0;
        if (mb0 < mmin) {
            mb0 = mmin;
            report_add("mb0<mmin, use mmin");
        }
        report_add("mb0=%.0f", mb0);

        {
            double lo, hi;
            if (!input_number("BS low %", &lo)) return;
            if (!input_number("BS high %", &hi)) return;
            bs = (lo + hi) / 2.0;
            if (slump > 60.0)
                bs += (slump - 60.0) / 20.0;
            bs = (double)(int)(bs + 0.5);
            report_add("Step06: BS=(lo+hi)/2+adj");
            report_add("BS=%.0f%%", bs);
            if (bs < 25.0 || bs > 50.0)
                report_add("check BS range!");
        }

        {
            double method;
            if (!input_number("1=mass 2=volume", &method)) return;
            if (method >= 2.0) {
                double rc, rs, rg, air;
                if (!input_number("Rc kg/m3", &rc)) return;
                if (!input_number("Rs kg/m3", &rs)) return;
                if (!input_number("Rg kg/m3", &rg)) return;
                if (!input_number("air % (0=1)", &air)) return;
                if (air <= 0.0) air = 1.0;
                double vagg = 1.0 - mb0 / rc - mw0 / 1000.0 - air / 100.0;
                double r = bs / (100.0 - bs);
                mg = vagg / (r / rs + 1.0 / rg);
                ms = r * mg;
                mg = (double)(int)(mg + 0.5);
                ms = (double)(int)(ms + 0.5);
                double vsum = mb0 / rc + ms / rs + mg / rg
                            + mw0 / 1000.0 + air / 100.0;
                report_add("Step07: volume method");
                report_add("Vagg=1-C/Rc-W/1000-air=%.4f", vagg);
                report_add("R=BS/(100-BS)=%.3f", r);
                report_add("MG=Vagg/(R/Rs+1/Rg)=%.0f", mg);
                report_add("MS=R*MG=%.0f", ms);
                report_add("Vsum=%.4f %s", vsum,
                           vsum > 0.99 && vsum < 1.01 ? "V=1 OK"
                                                      : "V!=1 CHECK!");
                report_add("rho m=C+S+G+W=%.0f", mb0 + ms + mg + mw0);
            }
            else {
                if (!input_number("mcp (0=2400)", &mcp)) return;
                if (mcp <= 0.0) mcp = 2400.0;
                double sum = mcp - mb0 - mw0;
                ms = sum * bs / 100.0;
                mg = sum - ms;
                ms = (double)(int)(ms + 0.5);
                mg = (double)(int)(mg + 0.5);
                report_add("Step07: ms+mg=mcp-mb0-mw0");
                report_add("=%.0f", sum);
                report_add("ms=sum*BS/100=%.0f", ms);
                report_add("mg=sum-ms=%.0f", mg);
            }
        }

        report_add("Step08: TABLE kg/m3");
        report_add("C=%.0f S=%.0f G=%.0f W=%.0f", mb0, ms, mg, mw0);
        report_add("W/B=%.3f BS=%.0f%% SUM=%.0f", wb, bs,
                   mb0 + ms + mg + mw0);
        {
            double y = ms / mb0, z = mg / mb0;
            report_add("C:S:G=1:%.2f:%.2f", y, z);
        }

        {
            double ft;
            if (!input_number("ftest MPa (0=skip)", &ft)) return;
            if (ft > 0.0) {
                double delta = ft - fcu0;
                report_add("Step09: try mix adjust");
                report_add("delta=ftest-fcu0=%.1f", delta);
                if (delta > 3.0)      { wb += 0.02; report_add("W/B +0.02"); }
                else if (delta > 1.0) { wb += 0.01; report_add("W/B +0.01"); }
                else if (delta < -3.0){ wb -= 0.02; report_add("W/B -0.02"); }
                else if (delta < -1.0){ wb -= 0.01; report_add("W/B -0.01"); }
                else                    report_add("W/B no change");
                mb0 = mw0 / wb;
                mb0 = (double)(int)(mb0 + 0.5);
                report_add("new W/B=%.3f C=%.0f", wb, mb0);
                report_add("new C:S:G=1:%.2f:%.2f",
                           ms / mb0, mg / mb0);
            }
        }

        {
            double t;
            if (!input_number("moist 1=yes 2=no", &t)) return;
            if (t < 2.0) {
                double sw, gw;
                if (!input_number("sand W%", &sw)) return;
                if (!input_number("stone W%", &gw)) return;
                double swet = ms * (1.0 + sw / 100.0);
                double gwet = mg * (1.0 + gw / 100.0);
                double wadd = mw0 - ms * sw / 100.0 - mg * gw / 100.0;
                report_add("Step10: site mix");
                report_add("S'=S(1+ws)=%.1f", swet);
                report_add("G'=G(1+wg)=%.1f", gwet);
                report_add("W'=W-S*ws-G*wg=%.1f", wadd);
                report_add("SITE: C=%.0f S'=%.1f", mb0, swet);
                report_add("G'=%.1f W'=%.1f", gwet, wadd);
            }
        }

        {
            double y = ms / mb0, z = mg / mb0;
            report_add("Step11: per 50kg cement");
            report_add("C=50 S=%.0f", 50.0 * y);
            report_add("G=%.0f W=%.0f", 50.0 * z, 50.0 * wb);
        }
        report_add("Result: W/B=%.3f BS=%.0f%%", wb, bs);

        if (!report_show()) return;
    }
}

/* 7. Site mix correction from lab mix */
void sitemix(void)
{
    for (;;) {
        double c, s, g, w, sw, gw;
        if (!input_number("C kg/m3", &c)) return;
        if (!input_number("S kg/m3", &s)) return;
        if (!input_number("G kg/m3", &g)) return;
        if (!input_number("W kg/m3", &w)) return;
        if (!input_number("sand W%", &sw)) return;
        if (!input_number("stone W%", &gw)) return;

        double swet = s * (1.0 + sw / 100.0);
        double gwet = g * (1.0 + gw / 100.0);
        double wadd = w - s * sw / 100.0 - g * gw / 100.0;

        report_begin();
        report_add("Site Mix Correction");
        report_add("Given: C=%.0f S=%.0f", c, s);
        report_add("G=%.0f W=%.0f", g, w);
        report_add("ws=%.1f%% wg=%.1f%%", sw, gw);
        report_add("Step01: S'=S(1+ws)");
        report_add("=%.0f(1+%.3f)=%.1f", s, sw / 100.0, swet);
        report_add("Step02: G'=G(1+wg)");
        report_add("=%.0f(1+%.3f)=%.1f", g, gw / 100.0, gwet);
        report_add("Step03: W'=W-S*ws-G*wg");
        report_add("=%.0f-%.1f-%.1f", w, s * sw / 100.0, g * gw / 100.0);
        report_add("W'=%.1f", wadd);
        report_add("TABLE: C=%.0f S'=%.1f", c, swet);
        report_add("G'=%.1f W'=%.1f", gwet, wadd);

        double cb;
        if (!input_number("C per batch (0=skip)", &cb)) return;
        if (cb > 0.0) {
            double k = cb / c;
            report_add("Step04: k=Cb/C=%.3f", k);
            report_add("S=%.1f G=%.1f W=%.1f",
                       swet * k, gwet * k, wadd * k);
        }
        report_add("Result: W'=%.1f", wadd);

        if (!report_show()) return;
    }
}

/* 16. Volume method check */
void volume(void)
{
    for (;;) {
        double mc, rc, ms, rs, mg, rg, mw, va;
        if (!input_number("Mc kg", &mc)) return;
        if (!input_number("Rc kg/m3", &rc)) return;
        if (!input_number("Ms kg", &ms)) return;
        if (!input_number("Rs kg/m3", &rs)) return;
        if (!input_number("Mg kg", &mg)) return;
        if (!input_number("Rg kg/m3", &rg)) return;
        if (!input_number("Mw kg", &mw)) return;
        if (!input_number("air % (0=1)", &va)) return;
        if (va <= 0.0) va = 1.0;

        double v = mc / rc + ms / rs + mg / rg + mw / 1000.0 + va / 100.0;
        double sum = mc + ms + mg + mw;
        double rho0 = sum / (1.0 - va / 100.0);

        report_begin();
        report_add("Volume Method");
        report_add("Given: Mc=%.0f Ms=%.0f", mc, ms);
        report_add("Mg=%.0f Mw=%.0f", mg, mw);
        report_add("Step01: V=Mc/Rc+Ms/Rs+");
        report_add("Mg/Rg+Mw/1000+air/100");
        report_add("V=%.4f", v);
        report_add(v > 0.995 && v < 1.005 ? "V~1 OK" : "V!=1 check");
        report_add("Step02: rho0=SUM/(1-air)");
        report_add("=%.0f/%.2f=%.1f", sum, 1.0 - va / 100.0, rho0);
        report_add("Result: V=%.4f rho0=%.1f", v, rho0);

        if (!report_show()) return;
    }
}
