/* Chapter 6: new program - Rankine earth pressure (active/passive) */
#include <math.h>
#include <stdio.h>
#include "ui.h"
#include "programs.h"

/* Rankine earth pressure: Ka/Kp coefficients, pressure at depth, total thrust.
   Handles a single homogeneous soil layer with optional surcharge. */
void rankine(void)
{
    for (;;) {
        double gamma, h, phi, q;
        if (!input_number("重度 g", &gamma)) return;
        if (!input_number("高度 h", &h)) return;
        if (!input_number("内摩擦角 phi deg", &phi)) return;
        if (!input_number("地面附加荷载 q", &q)) return;

        double r = phi * DEG2RAD;
        double Ka = tan(45.0 * DEG2RAD - r / 2.0);
        Ka = Ka * Ka;
        double Kp = tan(45.0 * DEG2RAD + r / 2.0);
        Kp = Kp * Kp;

        /* Active pressure at base: pa = Ka*(q + gamma*h) */
        double pa_top = Ka * q;
        double pa_base = Ka * (q + gamma * h);
        double Ea = 0.5 * Ka * gamma * h * h + Ka * q * h;

        /* Passive pressure at base: pp = Kp*(q + gamma*h) */
        double pp_top = Kp * q;
        double pp_base = Kp * (q + gamma * h);
        double Ep = 0.5 * Kp * gamma * h * h + Kp * q * h;

        report_begin();
        report_add("Rankine 土压力");
        report_add("已知：");
        report_add("g=%.1f  h=%.2f", gamma, h);
        report_add("phi=%.1f deg  q=%.1f", phi, q);

        report_add("步骤 1: 主动土压力系数 Ka");
        report_add("Ka=tan^2(45-phi/2)");
        report_add("=%.4f", Ka);

        report_add("步骤 2: 被动土压力系数 Kp");
        report_add("Kp=tan^2(45+phi/2)");
        report_add("=%.4f", Kp);

        report_add("步骤 3: 主动土压力分布");
        report_add("pa(顶)=Ka*q=%.2f kPa", pa_top);
        report_add("pa(底)=Ka*(q+g*h)=%.2f kPa", pa_base);
        report_add("主动合力 Ea=%.2f kN/m", Ea);

        report_add("步骤 4: 被动土压力分布");
        report_add("pp(顶)=Kp*q=%.2f kPa", pp_top);
        report_add("pp(底)=Kp*(q+g*h)=%.2f kPa", pp_base);
        report_add("被动合力 Ep=%.2f kN/m", Ep);

        report_add("结果：");
        report_add("Ka=%.4f  Kp=%.4f", Ka, Kp);
        report_add("Ea=%.2f kN/m  Ep=%.2f kN/m", Ea, Ep);

        if (!report_show()) return;
    }
}
