/* Chapter 5: earth pressure, slope stability and footing size */
#include <math.h>
#include <stdio.h>
#include "ui.h"
#include "programs.h"

/* 13. Earth pressure: p0 = K*g*h, E = 0.5*K*g*h^2 */
void earthp(void)
{
    for (;;) {
        double mode;
        if (!input_number("1=calc K 2=input K", &mode)) return;

        double gamma, h, K;
        double phi = 0.0;

        if (mode >= 2.0) {
            if (!input_number("Coefficient K", &K)) return;
            if (!input_number("Unit weight g", &gamma)) return;
            if (!input_number("Height h", &h)) return;
        }
        else {
            if (!input_number("Unit weight g", &gamma)) return;
            if (!input_number("Height h", &h)) return;
            if (!input_number("Friction phi deg", &phi)) return;
            double ktype;
            if (!input_number("0=rest 1=act 2=pas", &ktype)) return;

            double r = phi * DEG2RAD;
            if (ktype <= 0.5) {
                K = 1.0 - sin(r);
            }
            else if (ktype <= 1.5) {
                K = tan(45.0 * DEG2RAD - r / 2.0);
                K = K * K;
            }
            else {
                K = tan(45.0 * DEG2RAD + r / 2.0);
                K = K * K;
            }
        }

        double p0 = K * gamma * h;
        double E = 0.5 * K * gamma * h * h;

        report_begin();
        report_add("Earth Pressure");
        report_add("Given:");
        report_add("g=%.1f  h=%.2f", gamma, h);
        if (mode < 2.0)
            report_add("phi=%.1f deg", phi);

        report_add("Step 1: Coefficient K");
        if (mode >= 2.0) {
            report_add("K given");
        }
        else {
            report_add("K0=1-sin(phi)");
            report_add("Ka=tan2(45-phi/2)");
            report_add("Kp=tan2(45+phi/2)");
        }
        report_add("=%.3f", K);

        report_add("Step 2: Pressure p0");
        report_add("p0=K*g*h");
        report_add("=%.3f*%.1f*%.2f", K, gamma, h);
        report_add("=%.2f kPa", p0);

        report_add("Step 3: Total thrust E");
        report_add("E=0.5*K*g*h^2");
        report_add("=0.5*%.3f*%.1f*%.2f^2", K, gamma, h);
        report_add("=%.2f kN/m", E);

        report_add("Result: E=%.2f kN/m", E);

        if (!report_show()) return;
    }
}

/* 14. Slope stability: no-cohesion / planar slip / Taylor number */
void slope(void)
{
    for (;;) {
        double mode;
        if (!input_number("1=no-c 2=c 3=Taylor", &mode)) return;

        report_begin();
        report_add("Slope Stability");

        if (mode >= 3.0) {
            double c, g, H, Ns;
            if (!input_number("Cohesion c", &c)) return;
            if (!input_number("Unit weight g", &g)) return;
            if (!input_number("Height H", &H)) return;
            if (!input_number("Stability Ns", &Ns)) return;

            double Hc = c / (g * Ns);
            double Fs = Hc / H;

            report_add("Taylor method");
            report_add("Given:");
            report_add("c=%.1f  g=%.1f", c, g);
            report_add("H=%.2f  Ns=%.3f", H, Ns);

            report_add("Step 1: Critical height");
            report_add("Hc=c/(g*Ns)");
            report_add("=%.1f/(%.1f*%.3f)", c, g, Ns);
            report_add("=%.2f m", Hc);

            report_add("Step 2: Factor Fs");
            report_add("Fs=c/(g*H*Ns)");
            report_add("=%.1f/(%.1f*%.2f*%.3f)", c, g, H, Ns);
            report_add("=%.2f", Fs);

            report_add("Step 3: Verdict");
            report_add(Fs >= 1.0 ? "Fs>=1  SAFE" : "Fs<1  FAIL");
            report_add("Result: Fs=%.2f %s",
                       Fs, Fs >= 1.0 ? "SAFE" : "FAIL");
        }
        else if (mode >= 2.0) {
            double c, L, W, beta, phi;
            if (!input_number("Cohesion c", &c)) return;
            if (!input_number("Slip length L", &L)) return;
            if (!input_number("Weight W", &W)) return;
            if (!input_number("Slope beta deg", &beta)) return;
            if (!input_number("Friction phi deg", &phi)) return;

            double br = beta * DEG2RAD;
            double pr = phi * DEG2RAD;
            double denom = W * sin(br);
            double Fs = (c * L + W * cos(br) * tan(pr)) / denom;

            report_add("Planar slip");
            report_add("Given:");
            report_add("c=%.1f  L=%.2f", c, L);
            report_add("W=%.1f  beta=%.1f", W, beta);
            report_add("phi=%.1f deg", phi);

            report_add("Step 1: Resisting R");
            report_add("R=cL+Wcos(beta)tan(phi)");
            report_add("=%.1f*%.2f+%.1f*cos%.1f", c, L, W, beta);
            report_add("*tan%.1f", phi);

            report_add("Step 2: Driving D");
            report_add("D=Wsin(beta)");
            report_add("=%.1f*sin%.1f", W, beta);

            report_add("Step 3: Fs=R/D");
            report_add("=%.2f", Fs);

            report_add("Step 4: Verdict");
            report_add(Fs >= 1.0 ? "Fs>=1  SAFE" : "Fs<1  FAIL");
            report_add("Result: Fs=%.2f %s",
                       Fs, Fs >= 1.0 ? "SAFE" : "FAIL");
        }
        else {
            double phi, beta;
            if (!input_number("Friction phi deg", &phi)) return;
            if (!input_number("Slope beta deg", &beta)) return;

            double Fs = tan(phi * DEG2RAD) / tan(beta * DEG2RAD);

            report_add("Cohesionless");
            report_add("Given:");
            report_add("phi=%.1f  beta=%.1f", phi, beta);

            report_add("Step 1: Fs=tan(phi)/tan(beta)");
            report_add("=tan%.1f/tan%.1f", phi, beta);
            report_add("=%.3f", Fs);

            report_add("Step 2: Verdict");
            report_add(Fs >= 1.0 ? "Fs>=1  SAFE" : "Fs<1  FAIL");
            report_add("Result: Fs=%.2f %s",
                       Fs, Fs >= 1.0 ? "SAFE" : "FAIL");
        }

        if (!report_show()) return;
    }
}

/* 15. Footing size: A = Fk/(fa-g*d), b = A/l */
void footing(void)
{
    for (;;) {
        double Fk, fa, gamma, d, l;
        if (!input_number("Load Fk", &Fk)) return;
        if (!input_number("Bearing fa", &fa)) return;
        if (!input_number("Unit weight g", &gamma)) return;
        if (!input_number("Depth d", &d)) return;
        if (!input_number("Length l", &l)) return;

        double denom = fa - gamma * d;

        report_begin();
        report_add("Footing Size");
        report_add("Given:");
        report_add("Fk=%.1f  fa=%.1f", Fk, fa);
        report_add("g=%.1f  d=%.2f", gamma, d);
        report_add("l=%.2f", l);

        if (denom <= 0.0) {
            report_add("Error:");
            report_add("fa<=g*d invalid");
            report_add("increase fa");
            if (!report_show()) return;
            continue;
        }

        double A = Fk / denom;
        double b = A / l;

        report_add("Step 1: Net bearing");
        report_add("fa-g*d");
        report_add("=%.1f-%.1f*%.2f", fa, gamma, d);
        report_add("=%.2f kPa", denom);

        report_add("Step 2: Area A");
        report_add("A=Fk/(fa-g*d)");
        report_add("=%.1f/%.2f", Fk, denom);
        report_add("=%.2f m^2", A);

        report_add("Step 3: Width b");
        report_add("b=A/l");
        report_add("=%.2f/%.2f", A, l);
        report_add("=%.2f m", b);

        report_add("Result: b=%.2f m", b);

        if (!report_show()) return;
    }
}

/* GB 50007 bearing-capacity depth/width correction + strip footing width */
void bearcorr(void)
{
    for (;;) {
        double mode;
        if (!input_number("1=find fa 2=find b", &mode)) return;

        double fak, nb, nd, g, gm, d;
        if (!input_number("Charac. fak", &fak)) return;
        if (!input_number("Coeff nb", &nb)) return;
        if (!input_number("Coeff nd", &nd)) return;
        if (!input_number("Unit wt g", &g)) return;
        if (!input_number("Avg wt gm", &gm)) return;
        if (!input_number("Depth d", &d)) return;

        double de = (d < 0.5) ? 0.5 : d;

        report_begin();
        report_add("Bearing Corr. (GB50007)");
        report_add("Given:");
        report_add("fak=%.1f  nb=%.2f", fak, nb);
        report_add("nd=%.2f  g=%.1f", nd, g);
        report_add("gm=%.1f  d=%.2f", gm, d);

        report_add("Step 1: Formula");
        report_add("fa=fak+nb*g(b-3)");
        report_add("+nd*gm(d-0.5)");

        if (mode >= 2.0) {
            double Nk;
            if (!input_number("Line load Nk", &Nk)) return;

            double fa0 = fak + nd * gm * (de - 0.5) - gm * d;

            report_add("Step 2: Solve b (strip)");
            report_add("Nk=%.1f", Nk);

            double A = nb * g;
            double B = fa0 - 3.0 * nb * g;
            double C = -Nk;
            double disc = B * B - 4.0 * A * C;

            double b;
            if (A <= 0.0 || disc < 0.0) {
                if (fa0 <= 0.0) {
                    report_add("Error: fa<=gm*d");
                    report_add("increase fak");
                    if (!report_show()) return;
                    continue;
                }
                b = Nk / fa0;
                report_add("nb term zero");
                report_add("b=Nk/fa0");
                report_add("=%.1f/%.2f", Nk, fa0);
                report_add("=%.2f m", b);
            }
            else {
                double bq = (-B + sqrt(disc)) / (2.0 * A);
                if (bq >= 3.0 && bq <= 6.0) {
                    b = bq;
                    report_add("b in [3,6]");
                    report_add("=%.2f m", b);
                }
                else if (bq < 3.0) {
                    if (fa0 <= 0.0) {
                        report_add("Error: fa<=gm*d");
                        report_add("increase fak");
                        if (!report_show()) return;
                        continue;
                    }
                    b = Nk / fa0;
                    report_add("b<3: nb term=0");
                    report_add("b=Nk/fa0");
                    report_add("=%.2f m", b);
                }
                else {
                    double fa6 = fak + nb * g * 3.0 + nd * gm * (de - 0.5);
                    double denom = fa6 - gm * d;
                    if (denom <= 0.0) {
                        report_add("Error: fa<=gm*d");
                        if (!report_show()) return;
                        continue;
                    }
                    b = Nk / denom;
                    report_add("b>6: use b=6");
                    report_add("fa=fak+3nb*g+nd*gm");
                    report_add("*(d-0.5)");
                    report_add("b=Nk/(fa-gm*d)");
                    report_add("=%.2f m", b);
                }
            }

            report_add("Result: b=%.2f m", b);
        }
        else {
            double b;
            if (!input_number("Width b", &b)) return;
            double be = b < 3.0 ? 3.0 : (b > 6.0 ? 6.0 : b);
            double fa = fak + nb * g * (be - 3.0) + nd * gm * (de - 0.5);

            report_add("Step 2: Width clamp");
            report_add("b=%.2f -> be=%.2f", b, be);

            report_add("Step 3: fa");
            report_add("=%.1f+%.2f*%.1f*(%.2f-3)", fak, nb, g, be);
            report_add("+%.2f*%.1f*(%.2f-0.5)", nd, gm, de);
            report_add("=%.2f kPa", fa);

            report_add("Result: fa=%.2f kPa", fa);
        }

        if (!report_show()) return;
    }
}

/* Layered Rankine earth pressure: surcharge + groundwater + cohesion */
void earthlay(void)
{
    for (;;) {
        double ktype;
        if (!input_number("0=rest 1=act 2=pas", &ktype)) return;

        double N;
        if (!input_number("Layers N", &N)) return;
        int n = (int)N;
        if (n < 1) n = 1;
        if (n > 10) n = 10;

        double q;
        if (!input_number("Surcharge q", &q)) return;

        double gamma[10], phi[10], c[10], h[10];
        for (int i = 0; i < n; i++) {
            char pr[20];
            snprintf(pr, sizeof pr, "L%d g", i + 1);
            if (!input_number(pr, &gamma[i])) return;
            snprintf(pr, sizeof pr, "L%d phi deg", i + 1);
            if (!input_number(pr, &phi[i])) return;
            snprintf(pr, sizeof pr, "L%d c", i + 1);
            if (!input_number(pr, &c[i])) return;
            snprintf(pr, sizeof pr, "L%d h", i + 1);
            if (!input_number(pr, &h[i])) return;
        }

        double hw;
        if (!input_number("Water table hw", &hw)) return;

        double z[11];
        z[0] = 0.0;
        for (int i = 0; i < n; i++)
            z[i + 1] = z[i] + h[i];
        double H = z[n];

        double K[10];
        for (int i = 0; i < n; i++) {
            double r = phi[i] * DEG2RAD;
            if (ktype <= 0.5) {
                K[i] = 1.0 - sin(r);
            }
            else if (ktype <= 1.5) {
                K[i] = tan(45.0 * DEG2RAD - r / 2.0);
                K[i] *= K[i];
            }
            else {
                K[i] = tan(45.0 * DEG2RAD + r / 2.0);
                K[i] *= K[i];
            }
        }

        report_begin();
        report_add("Layered Earth Pressure");
        if (ktype <= 0.5)
            report_add("Mode: rest (K0)");
        else if (ktype <= 1.5)
            report_add("Mode: active (Ka)");
        else
            report_add("Mode: passive (Kp)");
        report_add("Given: q=%.1f hw=%.2f", q, hw);
        report_add("%d layers, H=%.2f m", n, H);

        double E = 0.0, M = 0.0;

        for (int i = 0; i < n; i++) {
            double zt = z[i], zb = z[i + 1];
            double hh = h[i];

            /* effective vertical stress at layer top (surcharge + layers above) */
            double svt = q;
            for (int j = 0; j < i; j++) {
                double zjt = z[j], zjb = z[j + 1];
                if (zjt >= hw)
                    svt += (gamma[j] - 10.0) * h[j];
                else if (zjb <= hw)
                    svt += gamma[j] * h[j];
                else
                    svt += gamma[j] * (hw - zjt) + (gamma[j] - 10.0) * (zjb - hw);
            }

            double gj;
            if (zt >= hw)
                gj = (gamma[i] - 10.0) * hh;
            else if (zb <= hw)
                gj = gamma[i] * hh;
            else
                gj = gamma[i] * (hw - zt) + (gamma[i] - 10.0) * (zb - hw);
            double svb = svt + gj;

            double rk = sqrt(K[i]);
            double cohes;
            if (ktype <= 0.5)
                cohes = 0.0;
            else if (ktype <= 1.5)
                cohes = -2.0 * c[i] * rk;
            else
                cohes = 2.0 * c[i] * rk;

            double sat = K[i] * svt + cohes;
            double sab = K[i] * svb + cohes;

            double ut = (zt > hw) ? 10.0 * (zt - hw) : 0.0;
            double ub = (zb > hw) ? 10.0 * (zb - hw) : 0.0;

            double pt = (sat > 0.0 ? sat : 0.0) + ut;
            double pb = (sab > 0.0 ? sab : 0.0) + ub;

            double ae, me;
            if (sat <= 0.0 && sab <= 0.0) {
                ae = 0.0;
                me = 0.0;
            }
            else if (sat >= 0.0 && sab >= 0.0) {
                ae = 0.5 * (sat + sab) * hh;
                double zc = zt + hh * (2.0 * sab + sat) / (3.0 * (sat + sab));
                me = ae * (H - zc);
            }
            else if (sat < 0.0 && sab > 0.0) {
                double z0 = zt + hh * (-sat) / (sab - sat);
                double t = zb - z0;
                ae = 0.5 * sab * t;
                double zc = z0 + 2.0 * t / 3.0;
                me = ae * (H - zc);
            }
            else {
                double z0 = zt + hh * sat / (sat - sab);
                double t = z0 - zt;
                ae = 0.5 * sat * t;
                double zc = zt + t / 3.0;
                me = ae * (H - zc);
            }

            double aw = 0.5 * (ut + ub) * hh;
            double mw = 0.0;
            if (aw > 0.0) {
                double zcw = zt + hh * (2.0 * ub + ut) / (3.0 * (ut + ub));
                mw = aw * (H - zcw);
            }

            E += ae + aw;
            M += me + mw;

            report_add("L%d g=%.1f phi=%.1f c=%.1f",
                       i + 1, gamma[i], phi[i], c[i]);
            report_add("K=%.3f sv=%.1f..%.1f", K[i], svt, svb);
            report_add("pa=%.1f..%.1f  E=%.2f", pt, pb, ae + aw);
        }

        report_add("Result:");
        report_add("Total E=%.2f kN/m", E);
        double y = (E > 0.0) ? M / E : 0.0;
        report_add("Acts y=%.2f m from base", y);

        if (!report_show()) return;
    }
}
