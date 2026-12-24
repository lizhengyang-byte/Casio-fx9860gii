/* Chapter 1: soil physical properties and classification (GB/T 50123/50145) */
#include "ui.h"
#include "programs.h"

/* 1. Three-phase relations: rd, e, n, Sr, rsat, r' */
void soilprop(void)
{
    for (;;) {
        double w, rho, Gs;
        if (!input_number("含水量 w%%", &w)) return;
        if (!input_number("密度 r g/cm3", &rho)) return;
        if (!input_number("比重 Gs", &Gs)) return;

        double wd = w / 100.0;
        double rhod = rho / (1.0 + wd);
        double e = Gs / rhod - 1.0;
        double n = e / (1.0 + e);
        double Sr = wd * Gs / e;            /* as a fraction */
        double rhosat = (Gs + e) / (1.0 + e);
        double rhosub = (Gs - 1.0) / (1.0 + e);

        report_begin();
        report_add("土的三相");
        report_add("已知：");
        report_add("w=%.1f%%  r=%.3f", w, rho);
        report_add("Gs=%.2f", Gs);

        report_add("步骤 1: 干密度 rd");
        report_add("rd=r/(1+w)");
        report_add("=%.3f/(1+%.3f)", rho, wd);
        report_add("=%.3f g/cm3", rhod);

        report_add("步骤 2: 孔隙比 e");
        report_add("e=Gs/rd-1");
        report_add("=%.2f/%.3f-1", Gs, rhod);
        report_add("=%.3f", e);

        report_add("步骤 3: 孔隙率 n");
        report_add("n=e/(1+e)*100%%");
        report_add("=%.3f/(1+%.3f)", e, e);
        report_add("=%.1f%%", n * 100.0);

        report_add("步骤 4: 湿度 Sr");
        report_add("Sr=w*Gs/e");
        report_add("=%.3f*%.2f/%.3f", wd, Gs, e);
        report_add("=%.3f=%.1f%%", Sr, Sr * 100.0);

        report_add("步骤 5: 密水密度 rsat");
        report_add("rsat=(Gs+e)/(1+e)");
        report_add("=(%.2f+%.3f)/%.3f", Gs, e, 1.0 + e);
        report_add("=%.3f g/cm3", rhosat);

        report_add("步骤 6: 浮重密度 r'");
        report_add("r'=(Gs-1)/(1+e)");
        report_add("=(%.2f-1)/%.3f", Gs, 1.0 + e);
        report_add("=%.3f g/cm3", rhosub);

        report_add("结果：");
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
        if (!input_number("液限 wL%%", &wL)) return;
        if (!input_number("塑限 wP%%", &wP)) return;
        if (!input_number("含水量 w%%", &w)) return;

        double Ip = wL - wP;
        double IL = (w - wP) / Ip;

        const char *state;
        if (IL <= 0.0)       state = "坚硬";
        else if (IL <= 0.25) state = "硬";
        else if (IL <= 0.75) state = "可塑";
        else if (IL <= 1.0)  state = "软";
        else                 state = "流塑";

        report_begin();
        report_add("阿达堡界限");
        report_add("已知：");
        report_add("wL=%.1f%%  wP=%.1f%%", wL, wP);
        report_add("w=%.1f%%", w);

        report_add("步骤 1: 塑性指数 Ip");
        report_add("Ip=wL-wP");
        report_add("=%.1f-%.1f", wL, wP);
        report_add("=%.1f%%", Ip);

        report_add("步骤 2: 浇固比 IL");
        report_add("IL=(w-wP)/Ip");
        report_add("=(%.1f-%.1f)/%.1f", w, wP, Ip);
        report_add("=%.2f", IL);

        report_add("步骤 3: 状态");
        report_add("IL=%.2f -> %s", IL, state);
        report_add("结果：%s", state);

        if (!report_show()) return;
    }
}

/* 3. Compaction: rd, K, pass/fail */
void compact(void)
{
    for (;;) {
        double rho, w, rhodmax, K0;
        if (!input_number("湿密度 r", &rho)) return;
        if (!input_number("含水量 w%%", &w)) return;
        if (!input_number("最大干密度", &rhodmax)) return;
        if (!input_number("要求压实度 K0%%", &K0)) return;

        double wd = w / 100.0;
        double rhod = rho / (1.0 + wd);
        double K = rhod / rhodmax * 100.0;

        report_begin();
        report_add("击实度");
        report_add("已知：");
        report_add("r=%.3f  w=%.1f%%", rho, w);
        report_add("rdmax=%.3f  K0=%.0f%%", rhodmax, K0);

        report_add("步骤 1: 干密度 rd");
        report_add("rd=r/(1+w)");
        report_add("=%.3f/(1+%.3f)", rho, wd);
        report_add("=%.3f g/cm3", rhod);

        report_add("步骤 2: 压实度 K");
        report_add("K=rd/rdmax*100%%");
        report_add("=%.3f/%.3f", rhod, rhodmax);
        report_add("=%.1f%%", K);

        report_add("步骤 3: 结论");
        report_add(K >= K0 ? "K>=K0  合格" : "K<K0  不合格");
        report_add("结果：%s", K >= K0 ? "合格" : "不合格");

        if (!report_show()) return;
    }
}

/* 4. Soil classification (simplified GB/T 50145) */
void soilcls(void)
{
    for (;;) {
        double P, B;
        if (!input_number("0.075mm通过率 P%%", &P)) return;
        if (P > 50.0) {
            if (!input_number("塑性指数 Ip", &B)) return;
        }
        else {
            if (!input_number("砾粒含量 P2%%", &B)) return;
        }

        const char *name;
        report_begin();
        report_add("土的分类");
        report_add("已知：");
        report_add("P0.075=%.1f%%", P);

        report_add("步骤 1: 粗细粒");
        if (P > 50.0) {
            report_add("P>50%% -> 细粒土");
            report_add("Ip=%.1f%%", B);
            report_add("步骤 2: 按 Ip 分类");
            if (B > 17.0) {
                report_add("Ip>17 -> 黏土");
                name = "黏土";
            }
            else if (B > 10.0) {
                report_add("10<Ip<=17");
                name = "粉质黏土";
            }
            else {
                report_add("Ip<=10 -> 粉土");
                name = "粉土";
            }
        }
        else {
            report_add("P<=50%% -> 粗粒土");
            report_add("砾 P2=%.1f%%", B);
            report_add("步骤 2: 砾/砂");
            if (B > 0.5 * (100.0 - P)) {
                report_add("砾>砂");
                name = "砾类土";
            }
            else {
                report_add("砂>=砾");
                name = "砂类土";
            }
        }
        report_add("结果：%s", name);

        if (!report_show()) return;
    }
}

/* 5. Relative density Dr (coarse-grained soil) */
void reldens(void)
{
    for (;;) {
        double mode;
        if (!input_number("1=直接e 2=由rd算", &mode)) return;

        double emax, emin;
        if (!input_number("最大孔隙比 emax", &emax)) return;
        if (!input_number("最小孔隙比 emin", &emin)) return;

        double Gs = 0.0, rhod = 0.0, e;
        if (mode >= 2.0) {
            if (!input_number("比重 Gs", &Gs)) return;
            if (!input_number("干密度 rd", &rhod)) return;
            e = Gs / rhod - 1.0;
        }
        else {
            if (!input_number("孔隙比 e", &e)) return;
        }

        double Dr = (emax - e) / (emax - emin) * 100.0;

        const char *state;
        if (Dr >= 67.0)      state = "密实";
        else if (Dr >= 33.0) state = "中密";
        else                 state = "松散";

        report_begin();
        report_add("相对密度");
        report_add("已知：");
        report_add("emax=%.3f emin=%.3f", emax, emin);
        if (mode >= 2.0) {
            report_add("Gs=%.2f  rd=%.3f", Gs, rhod);
            report_add("步骤 1: e=Gs/rd-1");
            report_add("=%.2f/%.3f-1", Gs, rhod);
            report_add("=%.3f", e);
        }
        else {
            report_add("e=%.3f", e);
        }

        report_add("步骤 2: Dr");
        report_add("Dr=(emax-e)/(emax-emin)");
        report_add("=(%.3f-%.3f)/(%.3f-%.3f)", emax, e, emax, emin);
        report_add("=%.1f%%", Dr);

        report_add("步骤 3: 状态");
        report_add("Dr=%.1f%% -> %s", Dr, state);
        report_add("结果：%s", state);

        if (!report_show()) return;
    }
}
