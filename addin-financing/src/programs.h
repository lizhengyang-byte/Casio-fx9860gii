#ifndef FIN_PROGRAMS_H
#define FIN_PROGRAMS_H

typedef void (*prog_func_t)(void);

typedef struct {
    const char *name;
    prog_func_t func;
} menu_item_t;

/* 16 engineering economics programs (menu order). */
void compfac(void);
void onepay(void);
void annuity(void);
void nomrate(void);
void gradser(void);
void netpv(void);
void irrate(void);
void payback(void);
void netav(void);
void npvr(void);
void breakvn(void);
void sensit(void);
void scheme(void);
void lifenav(void);
void value(void);
void deprec(void);

#endif /* FIN_PROGRAMS_H */
