#include <gint/display.h>
#include <gint/keyboard.h>
#include <gint/keycodes.h>
#include <fxlibc/printf.h>
#include "ui.h"
#include "programs.h"

/* 16 engineering economics programs, in textbook chapter order. */
static const menu_item_t menu[] = {
    { "Compound Factors", compfac  },
    { "Single Payment",   onepay   },
    { "Equal Series",     annuity  },
    { "Nom./Eff. Rate",   nomrate  },
    { "Arith/Geo Series", gradser  },
    { "Net Present Value",netpv    },
    { "Internal IRR",     irrate   },
    { "Payback Period",   payback  },
    { "Net Annual Value", netav    },
    { "NPV Rate",         npvr     },
    { "Break-Even",       breakvn  },
    { "Sensitivity",      sensit   },
    { "Scheme Compare",   scheme   },
    { "Unequal Lives",    lifenav  },
    { "Value Eng.",       value    },
    { "Depreciation",     deprec   },
};
#define MENU_COUNT ((int)(sizeof(menu) / sizeof(menu[0])))

int main(void)
{
    int sel = 0;   /* selected item */
    int top = 0;   /* first visible item */

    /* fxlibc printf has float formats disabled by default; enable them. */
    __printf_enable_fp();

    for (;;) {
        dclear(C_WHITE);
        dtext(COL_X(0), ROW_Y(0), C_BLACK, "Engineering Econ");

        for (int i = 0; i < 5 && top + i < MENU_COUNT; i++) {
            int item = top + i;
            dprint(COL_X(0), ROW_Y(1 + i), C_BLACK, "%c%s",
                   (item == sel) ? '>' : ' ', menu[item].name);
        }
        dtext(COL_X(0), ROW_Y(6), C_BLACK, "UP/DN=Select");
        dtext(COL_X(0), ROW_Y(7), C_BLACK, "EXE=Run");
        dupdate();

        key_event_t ev = getkey();
        int k = ev.key;

        if (k == KEY_EXE) {
            menu[sel].func();
        }
        else if (k == KEY_UP) {
            if (sel > 0) {
                sel--;
                if (sel < top) top = sel;
            }
        }
        else if (k == KEY_DOWN) {
            if (sel < MENU_COUNT - 1) {
                sel++;
                if (sel >= top + 5) top = sel - 4;
            }
        }
    }
    return 0;
}
