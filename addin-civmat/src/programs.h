#ifndef CIVMAT_PROGRAMS_H
#define CIVMAT_PROGRAMS_H

typedef void (*prog_func_t)(void);

typedef struct {
    const char *name;
    prog_func_t func;
} menu_item_t;

/* 16 civil material programs (menu order). */
void finemod(void);
void mixratio(void);
void matprop(void);
void cemstr(void);
void cemqual(void);
void concqual(void);
void sitemix(void);
void mortar(void);
void rebar(void);
void brick(void);
void aggrade(void);
void stone(void);
void asphalt(void);
void steelwt(void);
void alkali(void);
void volume(void);

#endif /* CIVMAT_PROGRAMS_H */
