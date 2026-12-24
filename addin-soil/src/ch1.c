/* Chapter 1: soil physical properties and classification (GB/T 50123/50145) */
#include "ui.h"
#include "programs.h"

/* 1. Three-phase relations: rd, e, n, Sr, rsat, r' */
void soilprop(void)
{
    for (;;) {
        double w, rho, Gs;
        if (!input_number("Water content w%", &w)) return;
        if (!input_number("Density r g/cm3", &rho)) return;
        if (!input_number("Spec.grav. Gs", &Gs)) return;

        double wd = w / 100.0;
        double rhod = rho / (1.0 + wd);
        double e = Gs / rhod - 1.0;
        double n = e / (1.0 + e);
        double Sr = wd * Gs / e;            /* as a fraction */
        double rhosat = (Gs + e) / (1.0 + e);
        double rhosub = (Gs - 1.0) / (1.0 + e);

        report_begin();
        report_add("Three-Phase Relations");
        report_add("Given:");
        report_add("w=%.1f%%  r=%.3f", w, rho);
        report_add("Gs=%.2f", Gs);

        report_add("Step 1: Dry density rd");
        report_add("rd=r/(1+w)");
        report_add("=%.3f/(1+%.3f)", rho, wd);
        report_add("=%.3f g/cm3", rhod);

        report_add("Step 2: Void ratio e");
        report_add("e=Gs/rd-1");
        report_add("=%.2f/%.3f-1", Gs, rhod);
        report_add("=%.3f", e);

        report_add("Step 3: Porosity n");
        report_add("n=e/(1+e)*100%%");
        report_add("=%.3f/(1+%.3f)", e, e);
        report_add("=%.1f%%", n * 100.0);

        report_add("Step 4: Saturation Sr");
        report_add("Sr=w*Gs/e");
        report_add("=%.3f*%.2f/%.3f", wd, Gs, e);
        report_add("=%.3f=%.1f%%", Sr, Sr * 100.0);

        report_add("Step 5: Sat. density rsat");
        report_add("rsat=(Gs+e)/(1+e)");
        report_add("=(%.2f+%.3f)/%.3f", Gs, e, 1.0 + e);
        report_add("=%.3f g/cm3", rhosat);

        report_add("Step 6: Sub. density r'");
        report_add("r'=(Gs-1)/(1+e)");
        report_add("=(%.2f-1)/%.3f", Gs, 1.0 + e);
        report_add("=%.3f g/cm3", rhosub);

        report_add("Result:");
        report_add("rd=%.3f e=%.3f", rhod, e);
        report_add("n=%.1f%% Sr=%.1f%%", n * 100.0, Sr * 100.0);
        report_add("rsat=%.3f r'=%.3f", rhosat, rhosub);

        if (!report_show()) return;
    }
}

/* 2. Atterberg limits and consistency state: Ip, IL, state */
void plastic(void)
{
    for (;;) {
        double wL, wP, w;
        if (!input_number("Liquid limit wL%", &wL)) return;
        if (!input_number("Plastic limit wP%", &wP)) return;
        if (!input_number("Water content w%", &w)) return;

        double Ip = wL - wP;
        double IL = (w - wP) / Ip;

        const char *state;
        if (IL <= 0.0)       state = "hard";
        else if (IL <= 0.25) state = "stiff";
        else if (IL <= 0.75) state = "plastic";
        else if (IL <= 1.0)  state = "soft";
        else                 state = "liquid";

        report_begin();
        report_add("Atterberg Limits");
        report_add("Given:");
        report_add("wL=%.1f%%  wP=%.1f%%", wL, wP);
        report_add("w=%.1f%%", w);

        report_add("Step 1: Plasticity Ip");
        report_add("Ip=wL-wP");
        report_add("=%.1f-%.1f", wL, wP);
        report_add("=%.1f%%", Ip);

        report_add("Step 2: Liquidity IL");
        report_add("IL=(w-wP)/Ip");
        report_add("=(%.1f-%.1f)/%.1f", w, wP, Ip);
        report_add("=%.2f", IL);

        report_add("Step 3: State");
        report_add("IL=%.2f -> %s", IL, state);
        report_add("Result: %s", state);

        if (!report_show()) return;
    }
}

/* 3. Compaction: rd, K, pass/fail */
void compact(void)
{
    for (;;) {
        double rho, w, rhodmax, K0;
        if (!input_number("Wet density r", &rho)) return;
        if (!input_number("Water content w%", &w)) return;
        if (!input_number("Max dry density", &rhodmax)) return;
        if (!input_number("Required K0%", &K0)) return;

        double wd = w / 100.0;
        double rhod = rho / (1.0 + wd);
        double K = rhod / rhodmax * 100.0;

        report_begin();
        report_add("Compaction");
        report_add("Given:");
        report_add("r=%.3f  w=%.1f%%", rho, w);
        report_add("rdmax=%.3f  K0=%.0f%%", rhodmax, K0);

        report_add("Step 1: Dry density rd");
        report_add("rd=r/(1+w)");
        report_add("=%.3f/(1+%.3f)", rho, wd);
        report_add("=%.3f g/cm3", rhod);

        report_add("Step 2: Compaction K");
        report_add("K=rd/rdmax*100%%");
        report_add("=%.3f/%.3f", rhod, rhodmax);
        report_add("=%.1f%%", K);

        report_add("Step 3: Verdict");
        report_add(K >= K0 ? "K>=K0  PASS" : "K<K0  FAIL");
        report_add("Result: %s", K >= K0 ? "PASS" : "FAIL");

        if (!report_show()) return;
    }
}

/* 4. Soil classification (simplified GB/T 50145) */
void soilcls(void)
{
    for (;;) {
        double P, B;
        if (!input_number("Fines P0.075%", &P)) return;
        if (P > 50.0) {
            if (!input_number("Plasticity Ip", &B)) return;
        }
        else {
            if (!input_number("Gravel P2%", &B)) return;
        }

        const char *name;
        report_begin();
        report_add("Soil Classification");
        report_add("Given:");
        report_add("P0.075=%.1f%%", P);

        report_add("Step 1: Coarse/fine");
        if (P > 50.0) {
            report_add("P>50%% -> fine soil");
            report_add("Ip=%.1f%%", B);
            report_add("Step 2: By Ip");
            if (B > 17.0) {
                report_add("Ip>17 -> CLAY");
                name = "CLAY";
            }
            else if (B > 10.0) {
                report_add("10<Ip<=17");
                name = "silty clay";
            }
            else {
                report_add("Ip<=10 -> SILT");
                name = "SILT";
            }
        }
        else {
            report_add("P<=50%% -> coarse soil");
            report_add("Gravel P2=%.1f%%", B);
            report_add("Step 2: gravel/sand");
            if (B > 0.5 * (100.0 - P)) {
                report_add("gravel>sand");
                name = "gravel soil";
            }
            else {
                report_add("sand>=gravel");
                name = "sand soil";
            }
        }
        report_add("Result: %s", name);

        if (!report_show()) return;
    }
}

/* 5. Relative density Dr (coarse-grained soil) */
void reldens(void)
{
    for (;;) {
        double mode;
        if (!input_number("1=e dir 2=from rd", &mode)) return;

        double emax, emin;
        if (!input_number("Void ratio emax", &emax)) return;
        if (!input_number("Void ratio emin", &emin)) return;

        double Gs = 0.0, rhod = 0.0, e;
        if (mode >= 2.0) {
            if (!input_number("Spec.grav. Gs", &Gs)) return;
            if (!input_number("Dry density rd", &rhod)) return;
            e = Gs / rhod - 1.0;
        }
        else {
            if (!input_number("Void ratio e", &e)) return;
        }

        double Dr = (emax - e) / (emax - emin) * 100.0;

        const char *state;
        if (Dr >= 67.0)      state = "dense";
        else if (Dr >= 33.0) state = "medium";
        else                 state = "loose";

        report_begin();
        report_add("Relative Density");
        report_add("Given:");
        report_add("emax=%.3f emin=%.3f", emax, emin);
        if (mode >= 2.0) {
            report_add("Gs=%.2f  rd=%.3f", Gs, rhod);
            report_add("Step 1: e=Gs/rd-1");
            report_add("=%.2f/%.3f-1", Gs, rhod);
            report_add("=%.3f", e);
        }
        else {
            report_add("e=%.3f", e);
        }

        report_add("Step 2: Dr");
        report_add("Dr=(emax-e)/(emax-emin)");
        report_add("=(%.3f-%.3f)/(%.3f-%.3f)", emax, e, emax, emin);
        report_add("=%.1f%%", Dr);

        report_add("Step 3: State");
        report_add("Dr=%.1f%% -> %s", Dr, state);
        report_add("Result: %s", state);

        if (!report_show()) return;
    }
}
