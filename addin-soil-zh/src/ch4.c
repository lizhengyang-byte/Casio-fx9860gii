/* Chapter 4: shear strength and bearing capacity (Chinese UI) */
#include <math.h>
#include "ui.h"
#include "programs.h"

/* 10. Coulomb law / direct-shear two-point / effective stress */
void shear(void)
{
    for (;;) {
        double mode;
        if (!input_number("1=库仑定律 2=两点法 3=有效应力", &mode)) return;

        report_begin();
        report_add("剪切强度");

        if (mode >= 3.0) {
            double s, u, c, phi;
            if (!input_number("正应力 s", &s)) return;
            if (!input_number("孔隙水压力 u", &u)) return;
            if (!input_number("有效粘聚力 c'", &c)) return;
            if (!input_number("有效内摩擦角 phi' deg", &phi)) return;

            double se = s - u;
            double tau = c + se * tan(phi * DEG2RAD);

            report_add("有效应力");
            report_add("已知：");
            report_add("s=%.1f  u=%.1f", s, u);
            report_add("c'=%.1f  phi'=%.1f deg", c, phi);

            report_add("步骤 1: 有效应力 s'");
            report_add("s'=s-u");
            report_add("=%.1f-%.1f", s, u);
            report_add("=%.1f kPa", se);

            report_add("步骤 2: 抗剪强度 tf");
            report_add("tf=c'+s'*tan(phi')");
            report_add("=%.1f+%.1f*tan%.1f", c, se, phi);
            report_add("=%.1f kPa", tau);

            report_add("结果: tf=%.1f kPa", tau);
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

            report_add("直接剪切两点法");
            report_add("已知：");
            report_add("s1=%.1f  t1=%.1f", s1, t1);
            report_add("s2=%.1f  t2=%.1f", s2, t2);

            report_add("步骤 1: tan(phi)");
            report_add("tan(phi)=(t2-t1)/(s2-s1)");
            report_add("=(%.1f-%.1f)/(%.1f-%.1f)", t2, t1, s2, s1);
            report_add("=%.3f", tanphi);

            report_add("步骤 2: 粘聚力 c");
            report_add("c=t1-s1*tan(phi)");
            report_add("=%.1f-%.1f*%.3f", t1, s1, tanphi);
            report_add("=%.1f kPa", c);

            report_add("步骤 3: 内摩擦角");
            report_add("phi=atan(tan(phi))");
            report_add("=atan(%.3f)", tanphi);
            report_add("=%.1f deg", phi);

            report_add("结果: c=%.1f phi=%.1f", c, phi);
        }
        else {
            double c, phi, sigma;
            if (!input_number("粘聚力 c", &c)) return;
            if (!input_number("内摩擦角 phi deg", &phi)) return;
            if (!input_number("正应力 s", &sigma)) return;

            double tau = c + sigma * tan(phi * DEG2RAD);

            report_add("库仑定律");
            report_add("已知：");
            report_add("c=%.1f  phi=%.1f deg", c, phi);
            report_add("s=%.1f", sigma);

            report_add("步骤 1: 抗剪强度 tf");
            report_add("tf=c+s*tan(phi)");
            report_add("=%.1f+%.1f*tan%.1f", c, sigma, phi);
            report_add("=%.1f kPa", tau);

            report_add("结果: tf=%.1f kPa", tau);
        }

        if (!report_show()) return;
    }
}

/* 11. Limit equilibrium: s1f = s3*T^2 + 2c*T, T = tan(45+phi/2) */
void limiteq(void)
{
    for (;;) {
        double mode;
        if (!input_number("1=求主应力 2=校验", &mode)) return;

        report_begin();
        report_add("极限平衡");

        if (mode >= 2.0) {
            double s1, s3, c, phi;
            if (!input_number("主应力 s1", &s1)) return;
            if (!input_number("次主应力 s3", &s3)) return;
            if (!input_number("粘聚力 c", &c)) return;
            if (!input_number("内摩擦角 phi deg", &phi)) return;

            double T = tan((45.0 + phi / 2.0) * DEG2RAD);
            double s1f = s3 * T * T + 2.0 * c * T;

            report_add("已知：");
            report_add("s1=%.1f  s3=%.1f", s1, s3);
            report_add("c=%.1f  phi=%.1f deg", c, phi);

            report_add("步骤 1: T=tan(45+phi/2)");
            report_add("=tan(45+%.1f/2)", phi);
            report_add("=%.3f", T);

            report_add("步骤 2: s1f=s3*T^2+2c*T");
            report_add("=%.1f*%.3f^2+2*%.1f*%.3f", s3, T, c, T);
            report_add("=%.2f kPa", s1f);

            report_add("步骤 3: 结论");
            report_add(s1 >= s1f ? "s1>=s1f  破坏" : "s1<s1f  安全");
            report_add("结果: %s", s1 >= s1f ? "破坏" : "安全");
        }
        else {
            double s3, c, phi;
            if (!input_number("次主应力 s3", &s3)) return;
            if (!input_number("粘聚力 c", &c)) return;
            if (!input_number("内摩擦角 phi deg", &phi)) return;

            double T = tan((45.0 + phi / 2.0) * DEG2RAD);
            double s1f = s3 * T * T + 2.0 * c * T;

            report_add("已知：");
            report_add("s3=%.1f  c=%.1f", s3, c);
            report_add("phi=%.1f deg", phi);

            report_add("步骤 1: T=tan(45+phi/2)");
            report_add("=tan(45+%.1f/2)", phi);
            report_add("=%.3f", T);

            report_add("步骤 2: s1f=s3*T^2+2c*T");
            report_add("=%.1f*%.3f^2+2*%.1f*%.3f", s3, T, c, T);
            report_add("=%.2f kPa", s1f);

            report_add("结果: s1f=%.2f kPa", s1f);
        }

        if (!report_show()) return;
    }
}

/* 12. Ultimate bearing capacity: Prandtl / Terzaghi */
void bearing(void)
{
    for (;;) {
        double mode;
        if (!input_number("1=Prandtl 2=Terzaghi", &mode)) return;

        double c, gamma, d, Nc, Nq;
        if (!input_number("粘聚力 c", &c)) return;
        if (!input_number("重度 g", &gamma)) return;
        if (!input_number("埋深 d", &d)) return;
        if (!input_number("承载力系数 Nc", &Nc)) return;
        if (!input_number("承载力系数 Nq", &Nq)) return;

        double q = gamma * d;

        report_begin();
        report_add("承载力");
        report_add("已知：");
        report_add("c=%.1f  g=%.1f", c, gamma);
        report_add("d=%.2f", d);
        report_add("Nc=%.1f  Nq=%.1f", Nc, Nq);
        report_add("(Nc,Nq 查图表）");

        report_add("步骤 1: 荷载 q");
        report_add("q=g*d");
        report_add("=%.1f*%.2f", gamma, d);
        report_add("=%.2f kPa", q);

        double qu;
        if (mode >= 2.0) {
            double B, Ng;
            if (!input_number("基础宽度 B", &B)) return;
            if (!input_number("承载力系数 Ng", &Ng)) return;

            report_add("步骤 2: Terzaghi");
            report_add("qu=cNc+qNq+0.5gBNg");
            report_add("=%.1f*%.1f+%.2f*%.1f", c, Nc, q, Nq);
            report_add("+0.5*%.1f*%.2f*%.1f", gamma, B, Ng);
            qu = c * Nc + q * Nq + 0.5 * gamma * B * Ng;
        }
        else {
            report_add("步骤 2: Prandtl");
            report_add("qu=cNc+qNq");
            report_add("=%.1f*%.1f+%.2f*%.1f", c, Nc, q, Nq);
            qu = c * Nc + q * Nq;
        }

        report_add("=%.2f kPa", qu);
        report_add("结果: qu=%.2f kPa", qu);

        if (!report_show()) return;
    }
}
