/* Chapter 5: earth pressure, slope stability and footing size (Chinese UI) */
#include <math.h>
#include <stdio.h>
#include "ui.h"
#include "programs.h"

/* 13. Earth pressure: p0 = K*g*h, E = 0.5*K*g*h^2 */
void earthp(void)
{
    for (;;) {
        double mode;
        if (!input_number("1=求系数 K 2=直接输入 K", &mode)) return;

        double gamma, h, K;
        double phi = 0.0;

        if (mode >= 2.0) {
            if (!input_number("系数 K", &K)) return;
            if (!input_number("重度 g", &gamma)) return;
            if (!input_number("高度 h", &h)) return;
        }
        else {
            if (!input_number("重度 g", &gamma)) return;
            if (!input_number("高度 h", &h)) return;
            if (!input_number("内摩擦角 phi deg", &phi)) return;
            double ktype;
            if (!input_number("0=静止 1=主动 2=被动", &ktype)) return;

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
        report_add("土压力");
        report_add("已知：");
        report_add("g=%.1f  h=%.2f", gamma, h);
        if (mode < 2.0)
            report_add("phi=%.1f deg", phi);

        report_add("步骤 1: 系数 K");
        if (mode >= 2.0) {
            report_add("K 已给定");
        }
        else {
            report_add("K0=1-sin(phi)");
            report_add("Ka=tan^2(45-phi/2)");
            report_add("Kp=tan^2(45+phi/2)");
        }
        report_add("=%.3f", K);

        report_add("步骤 2: 土压力 p0");
        report_add("p0=K*g*h");
        report_add("=%.3f*%.1f*%.2f", K, gamma, h);
        report_add("=%.2f kPa", p0);

        report_add("步骤 3: 合力 E");
        report_add("E=0.5*K*g*h^2");
        report_add("=0.5*%.3f*%.1f*%.2f^2", K, gamma, h);
        report_add("=%.2f kN/m", E);

        report_add("结果: E=%.2f kN/m", E);

        if (!report_show()) return;
    }
}

/* 14. Slope stability: no-cohesion / planar slip / Taylor number */
void slope(void)
{
    for (;;) {
        double mode;
        if (!input_number("1=无粘聚力 2=有粘聚力 3=Taylor", &mode)) return;

        report_begin();
        report_add("边坡稳定");

        if (mode >= 3.0) {
            double c, g, H, Ns;
            if (!input_number("粘聚力 c", &c)) return;
            if (!input_number("重度 g", &g)) return;
            if (!input_number("边坡高度 H", &H)) return;
            if (!input_number("稳定系数 Ns", &Ns)) return;

            double Hc = c / (g * Ns);
            double Fs = Hc / H;

            report_add("Taylor 法");
            report_add("已知：");
            report_add("c=%.1f  g=%.1f", c, g);
            report_add("H=%.2f  Ns=%.3f", H, Ns);

            report_add("步骤 1: 临界高度");
            report_add("Hc=c/(g*Ns)");
            report_add("=%.1f/(%.1f*%.3f)", c, g, Ns);
            report_add("=%.2f m", Hc);

            report_add("步骤 2: 安全系数 Fs");
            report_add("Fs=c/(g*H*Ns)");
            report_add("=%.1f/(%.1f*%.2f*%.3f)", c, g, H, Ns);
            report_add("=%.2f", Fs);

            report_add("步骤 3: 结论");
            report_add(Fs >= 1.0 ? "Fs>=1  安全" : "Fs<1  破坏");
            report_add("结果: Fs=%.2f %s",
                       Fs, Fs >= 1.0 ? "安全" : "破坏");
        }
        else if (mode >= 2.0) {
            double c, L, W, beta, phi;
            if (!input_number("粘聚力 c", &c)) return;
            if (!input_number("滑面长度 L", &L)) return;
            if (!input_number("滑体重量 W", &W)) return;
            if (!input_number("坡角 beta deg", &beta)) return;
            if (!input_number("内摩擦角 phi deg", &phi)) return;

            double br = beta * DEG2RAD;
            double pr = phi * DEG2RAD;
            double denom = W * sin(br);
            double Fs = (c * L + W * cos(br) * tan(pr)) / denom;

            report_add("平面滑动");
            report_add("已知：");
            report_add("c=%.1f  L=%.2f", c, L);
            report_add("W=%.1f  beta=%.1f", W, beta);
            report_add("phi=%.1f deg", phi);

            report_add("步骤 1: 抗力 R");
            report_add("R=cL+Wcos(beta)tan(phi)");
            report_add("=%.1f*%.2f+%.1f*cos%.1f", c, L, W, beta);
            report_add("*tan%.1f", phi);

            report_add("步骤 2: 滑动力 D");
            report_add("D=Wsin(beta)");
            report_add("=%.1f*sin%.1f", W, beta);

            report_add("步骤 3: Fs=R/D");
            report_add("=%.2f", Fs);

            report_add("步骤 4: 结论");
            report_add(Fs >= 1.0 ? "Fs>=1  安全" : "Fs<1  破坏");
            report_add("结果: Fs=%.2f %s",
                       Fs, Fs >= 1.0 ? "安全" : "破坏");
        }
        else {
            double phi, beta;
            if (!input_number("内摩擦角 phi deg", &phi)) return;
            if (!input_number("坡角 beta deg", &beta)) return;

            double Fs = tan(phi * DEG2RAD) / tan(beta * DEG2RAD);

            report_add("无粘聚力");
            report_add("已知：");
            report_add("phi=%.1f  beta=%.1f", phi, beta);

            report_add("步骤 1: Fs=tan(phi)/tan(beta)");
            report_add("=tan%.1f/tan%.1f", phi, beta);
            report_add("=%.3f", Fs);

            report_add("步骤 2: 结论");
            report_add(Fs >= 1.0 ? "Fs>=1  安全" : "Fs<1  破坏");
            report_add("结果: Fs=%.2f %s",
                       Fs, Fs >= 1.0 ? "安全" : "破坏");
        }

        if (!report_show()) return;
    }
}

/* 15. Footing size: A = Fk/(fa-g*d), b = A/l */
void footing(void)
{
    for (;;) {
        double Fk, fa, gamma, d, l;
        if (!input_number("荷载 Fk", &Fk)) return;
        if (!input_number("地基承载力 fa", &fa)) return;
        if (!input_number("重度 g", &gamma)) return;
        if (!input_number("埋深 d", &d)) return;
        if (!input_number("长度 l", &l)) return;

        double denom = fa - gamma * d;

        report_begin();
        report_add("基础尺寸");
        report_add("已知：");
        report_add("Fk=%.1f  fa=%.1f", Fk, fa);
        report_add("g=%.1f  d=%.2f", gamma, d);
        report_add("l=%.2f", l);

        if (denom <= 0.0) {
            report_add("错误：");
            report_add("fa<=g*d 无效");
            report_add("增大 fa");
            if (!report_show()) return;
            continue;
        }

        double A = Fk / denom;
        double b = A / l;

        report_add("步骤 1: 净承载力");
        report_add("fa-g*d");
        report_add("=%.1f-%.1f*%.2f", fa, gamma, d);
        report_add("=%.2f kPa", denom);

        report_add("步骤 2: 基底面积 A");
        report_add("A=Fk/(fa-g*d)");
        report_add("=%.1f/%.2f", Fk, denom);
        report_add("=%.2f m^2", A);

        report_add("步骤 3: 基础宽度 b");
        report_add("b=A/l");
        report_add("=%.2f/%.2f", A, l);
        report_add("=%.2f m", b);

        report_add("结果: b=%.2f m", b);

        if (!report_show()) return;
    }
}

/* GB 50007 bearing-capacity depth/width correction + strip footing width */
void bearcorr(void)
{
    for (;;) {
        double mode;
        if (!input_number("1=求承载力 2=求宽度", &mode)) return;

        double fak, nb, nd, g, gm, d;
        if (!input_number("特征值 fak", &fak)) return;
        if (!input_number("系数 nb", &nb)) return;
        if (!input_number("系数 nd", &nd)) return;
        if (!input_number("重度 g", &g)) return;
        if (!input_number("平均重度 gm", &gm)) return;
        if (!input_number("埋深 d", &d)) return;

        double de = (d < 0.5) ? 0.5 : d;

        report_begin();
        report_add("承载力修正 (GB50007)");
        report_add("已知：");
        report_add("fak=%.1f  nb=%.2f", fak, nb);
        report_add("nd=%.2f  g=%.1f", nd, g);
        report_add("gm=%.1f  d=%.2f", gm, d);

        report_add("步骤 1: 公式");
        report_add("fa=fak+nb*g(b-3)");
        report_add("+nd*gm(d-0.5)");

        if (mode >= 2.0) {
            double Nk;
            if (!input_number("线荷载 Nk", &Nk)) return;

            double fa0 = fak + nd * gm * (de - 0.5) - gm * d;

            report_add("步骤 2: 求基础宽度 b（条形基础）");
            report_add("Nk=%.1f", Nk);

            double A = nb * g;
            double B = fa0 - 3.0 * nb * g;
            double C = -Nk;
            double disc = B * B - 4.0 * A * C;

            double b;
            if (A <= 0.0 || disc < 0.0) {
                if (fa0 <= 0.0) {
                    report_add("错误: fa<=gm*d");
                    report_add("增大 fak");
                    if (!report_show()) return;
                    continue;
                }
                b = Nk / fa0;
                report_add("nb 项为 0");
                report_add("b=Nk/fa0");
                report_add("=%.1f/%.2f", Nk, fa0);
                report_add("=%.2f m", b);
            }
            else {
                double bq = (-B + sqrt(disc)) / (2.0 * A);
                if (bq >= 3.0 && bq <= 6.0) {
                    b = bq;
                    report_add("b 在 [3,6] 范围内");
                    report_add("=%.2f m", b);
                }
                else if (bq < 3.0) {
                    if (fa0 <= 0.0) {
                        report_add("错误: fa<=gm*d");
                        report_add("增大 fak");
                        if (!report_show()) return;
                        continue;
                    }
                    b = Nk / fa0;
                    report_add("b<3: nb 项为 0");
                    report_add("b=Nk/fa0");
                    report_add("=%.2f m", b);
                }
                else {
                    double fa6 = fak + nb * g * 3.0 + nd * gm * (de - 0.5);
                    double denom = fa6 - gm * d;
                    if (denom <= 0.0) {
                        report_add("错误: fa<=gm*d");
                        if (!report_show()) return;
                        continue;
                    }
                    b = Nk / denom;
                    report_add("b>6: 取 b=6");
                    report_add("fa=fak+3nb*g+nd*gm");
                    report_add("*(d-0.5)");
                    report_add("b=Nk/(fa-gm*d)");
                    report_add("=%.2f m", b);
                }
            }

            report_add("结果: b=%.2f m", b);
        }
        else {
            double b;
            if (!input_number("基础宽度 b", &b)) return;
            double be = b < 3.0 ? 3.0 : (b > 6.0 ? 6.0 : b);
            double fa = fak + nb * g * (be - 3.0) + nd * gm * (de - 0.5);

            report_add("步骤 2: 宽度限幅");
            report_add("b=%.2f -> be=%.2f", b, be);

            report_add("步骤 3: fa");
            report_add("=%.1f+%.2f*%.1f*(%.2f-3)", fak, nb, g, be);
            report_add("+%.2f*%.1f*(%.2f-0.5)", nd, gm, de);
            report_add("=%.2f kPa", fa);

            report_add("结果: fa=%.2f kPa", fa);
        }

        if (!report_show()) return;
    }
}

/* Layered Rankine earth pressure: surcharge + groundwater + cohesion */
void earthlay(void)
{
    for (;;) {
        double ktype;
        if (!input_number("0=静止 1=主动 2=被动", &ktype)) return;

        double N;
        if (!input_number("层数 N", &N)) return;
        int n = (int)N;
        if (n < 1) n = 1;
        if (n > 10) n = 10;

        double q;
        if (!input_number("附加荷载 q", &q)) return;

        double gamma[10], phi[10], c[10], h[10];
        for (int i = 0; i < n; i++) {
            char pr[20];
            snprintf(pr, sizeof pr, "第%d层 重度 g", i + 1);
            if (!input_number(pr, &gamma[i])) return;
            snprintf(pr, sizeof pr, "第%d层 内摩擦角 phi deg", i + 1);
            if (!input_number(pr, &phi[i])) return;
            snprintf(pr, sizeof pr, "第%d层 粘聚力 c", i + 1);
            if (!input_number(pr, &c[i])) return;
            snprintf(pr, sizeof pr, "第%d层 厚度 h", i + 1);
            if (!input_number(pr, &h[i])) return;
        }

        double hw;
        if (!input_number("地下水位深度 hw", &hw)) return;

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
        report_add("分层土压力 (Rankine)");
        report_add("已知：");
        report_add("N=%d  q=%.1f  hw=%.2f", n, q, hw);

        double sig_top = 0.0, sig_bottom = 0.0;
        double E_total = 0.0;
        for (int i = 0; i < n; i++) {
            double z_top = z[i];
            double z_bot = z[i + 1];
            double gamma_eff = gamma[i];
            if (z_top > hw) gamma_eff -= 10.0;
            else if (z_bot > hw) {
                /* partially submerged - simplify: use buoyant below hw */
            }
            double sigma_v = q;
            for (int j = 0; j < i; j++) {
                double gj = gamma[j];
                if (z[j+1] > hw && z[j] < hw) {
                    double h_sub = z[j+1] - hw;
                    double h_dry = hw - z[j];
                    sigma_v += gj * h_dry + (gj - 10.0) * h_sub;
                } else if (z[j] >= hw) {
                    sigma_v += (gj - 10.0) * h[j];
                } else {
                    sigma_v += gj * h[j];
                }
            }
            double h_above = z_top > hw ? 0.0 : (z_bot - hw > 0 ? z_bot - hw : 0.0);
            double h_below = z_top > hw ? h[i] : (z_bot > hw ? z_bot - hw : 0.0);
            double sv_top = q;
            for (int j = 0; j < i; j++) {
                double gj = gamma[j];
                if (z[j+1] > hw && z[j] < hw) {
                    sv_top += gj * (hw - z[j]) + (gj - 10.0) * (z[j+1] - hw);
                } else if (z[j] >= hw) {
                    sv_top += (gj - 10.0) * h[j];
                } else {
                    sv_top += gj * h[j];
                }
            }
            double sv_bot = sv_top + (z_top >= hw ? (gamma[i] - 10.0) * h[i] :
                                     (z_bot <= hw ? gamma[i] * h[i] :
                                      gamma[i] * (hw - z_top) + (gamma[i] - 10.0) * (z_bot - hw)));
            double p_top = K[i] * sv_top - 2.0 * c[i] * sqrt(K[i]);
            double p_bot = K[i] * sv_bot - 2.0 * c[i] * sqrt(K[i]);
            double E_layer = 0.5 * (p_top + p_bot) * h[i];
            if (E_layer < 0.0) E_layer = 0.0;
            E_total += E_layer;

            report_add("第%d层: K=%.3f p_top=%.1f p_bot=%.1f E=%.1f",
                       i + 1, K[i], p_top, p_bot, E_layer);
        }

        report_add("结果: 总合力 E=%.2f kN/m", E_total);

        if (!report_show()) return;
    }
}
