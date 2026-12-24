#ifndef SOIL_PROGRAMS_H
#define SOIL_PROGRAMS_H

typedef void (*prog_func_t)(void);

typedef struct {
    const char *name;
    prog_func_t func;
} menu_item_t;

/* The 15 soil mechanics programs (menu order). */
void soilprop(void);
void plastic(void);
void compact(void);
void soilcls(void);
void selfwt(void);
void baseprs(void);
void addstr(void);
void comprs(void);
void settle(void);
void shear(void);
void limiteq(void);
void bearing(void);
void earthp(void);
void slope(void);
void footing(void);
void reldens(void);
void bearcorr(void);
void earthlay(void);

#endif /* SOIL_PROGRAMS_H */
