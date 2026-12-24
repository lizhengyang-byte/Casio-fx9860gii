/* Chapter 1: time value of money (compound factors and series) */
#include <math.h>
#include "ui.h"
#include "programs.h"

/* 1. Compound factors: F/P P/F F/A A/F P/A A/P (table output) */
void compfac(void)
{
    for (;;) {
        double i, n;
        if (!input_number("i (decimal)", &i)) return;
        if (!input_number("n (years)", &n)) return;
        if (i <= 0.0 || n < 1.0) {
            report_begin();
            report_add("Invalid input");
            report_add("Need i>0 and n>=1");
            if (!report_show()) return;
            continue;
        }

        double d = pow(1.0 + i, n);        /* (1+i)^n */
        double fp = d;
        double pf = 1.0 / d;
        double fa = (d - 1.0) / i;
        double af = i / (d - 1.0);
        double pa = (d - 1.0) / (i * d);
        double ap = i * d / (d - 1.0);

        report_begin();
        report_add("Compound Factors");
        report_add("Given: i=%.4f n=%.0f", i, n);
        report_add("TABLE: factor value");
        report_add("F/P= %.4f", fp);
        report_add("P/F= %.4f", pf);
        report_add("F/A= %.4f", fa);
        report_add("A/F= %.4f", af);
        report_add("P/A= %.4f", pa);
        report_add("A/P= %.4f", ap);
        report_add("Result:");
        report_add("(1+i)^n=%.4f", d);

        if (!report_show()) return;
    }
}

/* 2. Single payment: F=P(1+i)^n / P=F(1+i)^-n */
void onepay(void)
{
    for (;;) {
        double mode;
        if (!input_number("1=F/P 2=P/F", &mode)) return;

        double i, n;
        if (!input_number("i (decimal)", &i)) return;
        if (!input_number("n (years)", &n)) return;

        double d = pow(1.0 + i, n);

        report_begin();
        if (mode >= 2.0) {
            double F;
            if (!input_number("F future", &F)) return;
            double P = F / d;
            report_add("Single Payment P/F");
            report_add("Given: F=%.2f", F);
            report_add("i=%.4f n=%.0f", i, n);
            report_add("Step 1: P=F/(1+i)^n");
            report_add("=%.2f/%.4f", F, d);
            report_add("P=%.2f", P);
            report_add("Result: P=%.2f", P);
        }
        else {
            double P;
            if (!input_number("P present", &P)) return;
            double F = P * d;
            report_add("Single Payment F/P");
            report_add("Given: P=%.2f", P);
            report_add("i=%.4f n=%.0f", i, n);
            report_add("Step 1: F=P(1+i)^n");
            report_add("=%.2f*%.4f", P, d);
            report_add("F=%.2f", F);
            report_add("Result: F=%.2f", F);
        }

        if (!report_show()) return;
    }
}

/* 3. Equal series: F/A, A/F, P/A, A/P */
void annuity(void)
{
    for (;;) {
        double mode;
        if (!input_number("1=F/A 2=A/F", &mode)) return;
        if (!input_number("3=P/A 4=A/P", &mode)) return;

        double i, n;
        if (!input_number("i (decimal)", &i)) return;
        if (!input_number("n (years)", &n)) return;

        double d = pow(1.0 + i, n);
        double fa = (d - 1.0) / i;
        double af = i / (d - 1.0);
        double pa = (d - 1.0) / (i * d);
        double ap = i * d / (d - 1.0);

        report_begin();
        report_add("Equal Series");
        report_add("Given: i=%.4f n=%.0f", i, n);

        if (mode >= 4.0) {
            double P;
            if (!input_number("P present", &P)) return;
            double A = P * ap;
            report_add("Step 1: A=P(A/P,i,n)");
            report_add("(A/P)=%.4f", ap);
            report_add("=%.2f*%.4f", P, ap);
            report_add("A=%.2f", A);
            report_add("Result: A=%.2f", A);
        }
        else if (mode >= 3.0) {
            double A;
            if (!input_number("A annuity", &A)) return;
            double P = A * pa;
            report_add("Step 1: P=A(P/A,i,n)");
            report_add("(P/A)=%.4f", pa);
            report_add("=%.2f*%.4f", A, pa);
            report_add("P=%.2f", P);
            report_add("Result: P=%.2f", P);
        }
        else if (mode >= 2.0) {
            double F;
            if (!input_number("F future", &F)) return;
            double A = F * af;
            report_add("Step 1: A=F(A/F,i,n)");
            report_add("(A/F)=%.4f", af);
            report_add("=%.2f*%.4f", F, af);
            report_add("A=%.2f", A);
            report_add("Result: A=%.2f", A);
        }
        else {
            double A;
            if (!input_number("A annuity", &A)) return;
            double F = A * fa;
            report_add("Step 1: F=A(F/A,i,n)");
            report_add("(F/A)=%.4f", fa);
            report_add("=%.2f*%.4f", A, fa);
            report_add("F=%.2f", F);
            report_add("Result: F=%.2f", F);
        }

        if (!report_show()) return;
    }
}

/* 4. Nominal/effective interest rate */
void nomrate(void)
{
    for (;;) {
        double mode;
        if (!input_number("1=discr 2=cont", &mode)) return;

        report_begin();
        report_add("Nom./Eff. Rate");
        if (mode >= 2.0) {
            double er;
            if (!input_number("e^r (calc first)", &er)) return;
            double ie = er - 1.0;
            report_add("Given: e^r=%.6f", er);
            report_add("Step 1: i=e^r-1");
            report_add("=%.6f-1", er);
            report_add("i=%.6f", ie);
            report_add("=%.4f%%", ie * 100.0);
            report_add("Result: i=%.4f%%", ie * 100.0);
        }
        else {
            double r, m;
            if (!input_number("r% nominal", &r)) return;
            if (!input_number("m per year", &m)) return;
            double ie = pow(1.0 + r / 100.0 / m, m) - 1.0;
            report_add("Given: r=%.2f%% m=%.0f", r, m);
            report_add("Step 1: i=(1+r/m)^m-1");
            report_add("=(1+%.4f)^%.0f-1", r / 100.0 / m, m);
            report_add("i=%.6f", ie);
            report_add("=%.4f%%", ie * 100.0);
            report_add("Result: i=%.4f%%", ie * 100.0);
        }

        if (!report_show()) return;
    }
}

/* 5. Arithmetic / geometric gradient series */
void gradser(void)
{
    for (;;) {
        double mode;
        if (!input_number("1=arith 2=geo", &mode)) return;

        double i, n;
        if (!input_number("i (decimal)", &i)) return;
        if (!input_number("n (years)", &n)) return;

        double d = pow(1.0 + i, n);

        report_begin();
        if (mode >= 2.0) {
            /* geometric series, q=1+g */
            double A1, q;
            if (!input_number("A1 first", &A1)) return;
            if (!input_number("q=1+g", &q)) return;
            report_add("Geo Gradient Series");
            report_add("Given: A1=%.2f q=%.4f", A1, q);
            report_add("i=%.4f n=%.0f", i, n);

            double P;
            if (fabs(d - q) < 1e-9) {
                P = A1 * n / (1.0 + i);
                report_add("Step 1: q=1+i special");
                report_add("P=n*A1/(1+i)");
                report_add("=%.0f*%.2f/%.4f", n, A1, 1.0 + i);
            }
            else {
                double x = pow(q / (1.0 + i), n);
                P = A1 * (1.0 - x) / (1.0 + i - q);
                report_add("Step 1: P=A1[1-(q/(1+i))^n]");
                report_add("/(1+i-q)");
                report_add("q/(1+i)=%.4f", q / (1.0 + i));
                report_add("^n=%.4f", x);
                report_add("=%.2f(1-%.4f)/%.4f", A1, x, 1.0 + i - q);
            }
            report_add("P=%.2f", P);
            report_add("Result: P=%.2f", P);
        }
        else {
            /* arithmetic gradient */
            double A1, G;
            if (!input_number("A1 first", &A1)) return;
            if (!input_number("G step", &G)) return;
            report_add("Arith Gradient Series");
            report_add("Given: A1=%.2f G=%.2f", A1, G);
            report_add("i=%.4f n=%.0f", i, n);

            double fa = (d - 1.0) / i;
            double F = (A1 + G / i) * fa - G * n / i;
            double P = (A1 + G / i) * (d - 1.0) / (i * d)
                       - (G / i) * n / d;
            report_add("Step 1: F=(A1+G/i)(F/A)");
            report_add("-G*n/i");
            report_add("(F/A)=%.4f", fa);
            report_add("=%.2f*%.4f-%.2f", A1 + G / i, fa, G * n / i);
            report_add("F=%.2f", F);
            report_add("Step 2: P=(A1+G/i)(P/A)");
            report_add("-(G/i)n/(1+i)^n");
            report_add("(P/A)=%.4f", (d - 1.0) / (i * d));
            report_add("=%.2f*%.4f-%.2f",
                       A1 + G / i, (d - 1.0) / (i * d), (G / i) * n / d);
            report_add("P=%.2f", P);
            report_add("Result: F=%.2f P=%.2f", F, P);
        }

        if (!report_show()) return;
    }
}
