/* Chapter 4: shear strength and bearing capacity */
#include <math.h>
#include "ui.h"
#include "programs.h"

/* 10. Coulomb law / direct-shear two-point / effective stress */
void shear(void)
{
    for (;;) {
        double mode;
        if (!input_number("1=Coul 2=2pt 3=eff", &mode)) return;

        report_begin();
        report_add("Shear Strength");

        if (mode >= 3.0) {
            double s, u, c, phi;
            if (!input_number("Normal stress s", &s)) return;
            if (!input_number("Pore pressure u", &u)) return;
            if (!input_number("Cohesion c'", &c)) return;
            if (!input_number("Friction phi' deg", &phi)) return;

            double se = s - u;
            double tau = c + se * tan(phi * DEG2RAD);

            report_add("Effective stress");
            report_add("Given:");
            report_add("s=%.1f  u=%.1f", s, u);
            report_add("c'=%.1f  phi'=%.1f deg", c, phi);

            report_add("Step 1: Effective s'");
            report_add("s'=s-u");
            report_add("=%.1f-%.1f", s, u);
            report_add("=%.1f kPa", se);

            report_add("Step 2: Strength tf");
            report_add("tf=c'+s'*tan(phi')");
            report_add("=%.1f+%.1f*tan%.1f", c, se, phi);
            report_add("=%.1f kPa", tau);

            report_add("Result: tf=%.1f kPa", tau);
        }
        else if (mode >= 2.0) {
            double s1, t1, s2, t2;
            if (!input_number("s1", &s1)) return;
            if (!input_number("t1", &t1)) return;
            if (!input_number("s2", &s2)) return;
            if (!input_number("t2", &t2)) return;

            double tanphi = (t2 - t1) / (s2 - s1);
            double c = t1 - s1 * tanphi;
            double phi = atan(tanphi) * RAD2DEG;

            report_add("Direct shear 2-pt");
            report_add("Given:");
            report_add("s1=%.1f  t1=%.1f", s1, t1);
            report_add("s2=%.1f  t2=%.1f", s2, t2);

            report_add("Step 1: tan(phi)");
            report_add("tan(phi)=(t2-t1)/(s2-s1)");
            report_add("=(%.1f-%.1f)/(%.1f-%.1f)", t2, t1, s2, s1);
            report_add("=%.3f", tanphi);

            report_add("Step 2: Cohesion c");
            report_add("c=t1-s1*tan(phi)");
            report_add("=%.1f-%.1f*%.3f", t1, s1, tanphi);
            report_add("=%.1f kPa", c);

            report_add("Step 3: Friction angle");
            report_add("phi=atan(tan(phi))");
            report_add("=atan(%.3f)", tanphi);
            report_add("=%.1f deg", phi);

            report_add("Result: c=%.1f phi=%.1f", c, phi);
        }
        else {
            double c, phi, sigma;
            if (!input_number("Cohesion c", &c)) return;
            if (!input_number("Friction phi deg", &phi)) return;
            if (!input_number("Normal stress s", &sigma)) return;

            double tau = c + sigma * tan(phi * DEG2RAD);

            report_add("Coulomb law");
            report_add("Given:");
            report_add("c=%.1f  phi=%.1f deg", c, phi);
            report_add("s=%.1f", sigma);

            report_add("Step 1: Strength tf");
            report_add("tf=c+s*tan(phi)");
            report_add("=%.1f+%.1f*tan%.1f", c, sigma, phi);
            report_add("=%.1f kPa", tau);

            report_add("Result: tf=%.1f kPa", tau);
        }

        if (!report_show()) return;
    }
}

/* 11. Limit equilibrium: s1f = s3*T^2 + 2c*T, T = tan(45+phi/2) */
void limiteq(void)
{
    for (;;) {
        double mode;
        if (!input_number("1=find s1f 2=check", &mode)) return;

        report_begin();
        report_add("Limit Equilibrium");

        if (mode >= 2.0) {
            double s1, s3, c, phi;
            if (!input_number("Major stress s1", &s1)) return;
            if (!input_number("Minor stress s3", &s3)) return;
            if (!input_number("Cohesion c", &c)) return;
            if (!input_number("Friction phi deg", &phi)) return;

            double T = tan((45.0 + phi / 2.0) * DEG2RAD);
            double s1f = s3 * T * T + 2.0 * c * T;

            report_add("Given:");
            report_add("s1=%.1f  s3=%.1f", s1, s3);
            report_add("c=%.1f  phi=%.1f deg", c, phi);

            report_add("Step 1: T=tan(45+phi/2)");
            report_add("=tan(45+%.1f/2)", phi);
            report_add("=%.3f", T);

            report_add("Step 2: s1f=s3*T^2+2c*T");
            report_add("=%.1f*%.3f^2+2*%.1f*%.3f", s3, T, c, T);
            report_add("=%.2f kPa", s1f);

            report_add("Step 3: Verdict");
            report_add(s1 >= s1f ? "s1>=s1f  FAIL" : "s1<s1f  SAFE");
            report_add("Result: %s", s1 >= s1f ? "FAIL" : "SAFE");
        }
        else {
            double s3, c, phi;
            if (!input_number("Minor stress s3", &s3)) return;
            if (!input_number("Cohesion c", &c)) return;
            if (!input_number("Friction phi deg", &phi)) return;

            double T = tan((45.0 + phi / 2.0) * DEG2RAD);
            double s1f = s3 * T * T + 2.0 * c * T;

            report_add("Given:");
            report_add("s3=%.1f  c=%.1f", s3, c);
            report_add("phi=%.1f deg", phi);

            report_add("Step 1: T=tan(45+phi/2)");
            report_add("=tan(45+%.1f/2)", phi);
            report_add("=%.3f", T);

            report_add("Step 2: s1f=s3*T^2+2c*T");
            report_add("=%.1f*%.3f^2+2*%.1f*%.3f", s3, T, c, T);
            report_add("=%.2f kPa", s1f);

            report_add("Result: s1f=%.2f kPa", s1f);
        }

        if (!report_show()) return;
    }
}

/* 12. Ultimate bearing capacity: Prandtl / Terzaghi */
void bearing(void)
{
    for (;;) {
        double mode;
        if (!input_number("1=Prandtl 2=Terz", &mode)) return;

        double c, gamma, d, Nc, Nq;
        if (!input_number("Cohesion c", &c)) return;
        if (!input_number("Unit weight g", &gamma)) return;
        if (!input_number("Depth d", &d)) return;
        if (!input_number("Factor Nc", &Nc)) return;
        if (!input_number("Factor Nq", &Nq)) return;

        double q = gamma * d;

        report_begin();
        report_add("Bearing Capacity");
        report_add("Given:");
        report_add("c=%.1f  g=%.1f", c, gamma);
        report_add("d=%.2f", d);
        report_add("Nc=%.1f  Nq=%.1f", Nc, Nq);
        report_add("(Nc,Nq from chart)");

        report_add("Step 1: Surcharge q");
        report_add("q=g*d");
        report_add("=%.1f*%.2f", gamma, d);
        report_add("=%.2f kPa", q);

        double qu;
        if (mode >= 2.0) {
            double B, Ng;
            if (!input_number("Width B", &B)) return;
            if (!input_number("Factor Ng", &Ng)) return;

            report_add("Step 2: Terzaghi");
            report_add("qu=cNc+qNq+0.5gBNg");
            report_add("=%.1f*%.1f+%.2f*%.1f", c, Nc, q, Nq);
            report_add("+0.5*%.1f*%.2f*%.1f", gamma, B, Ng);
            qu = c * Nc + q * Nq + 0.5 * gamma * B * Ng;
        }
        else {
            report_add("Step 2: Prandtl");
            report_add("qu=cNc+qNq");
            report_add("=%.1f*%.1f+%.2f*%.1f", c, Nc, q, Nq);
            qu = c * Nc + q * Nq;
        }

        report_add("=%.2f kPa", qu);
        report_add("Result: qu=%.2f kPa", qu);

        if (!report_show()) return;
    }
}
