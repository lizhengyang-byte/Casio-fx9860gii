#include <gint/display.h>
#include <gint/keyboard.h>
#include <gint/keycodes.h>
#include <fxlibc/printf.h>
#include "ui.h"
#include "programs.h"

/* 16 civil material programs, in textbook chapter order. */
static const menu_item_t menu[] = {
    { "Sand Fineness",   finemod  },
    { "Concrete Mix",    mixratio },
    { "Material Prop.",  matprop  },
    { "Cement Strength", cemstr   },
    { "Cement Grade",    cemqual  },
    { "Concrete Grade",  concqual },
    { "Site Mix Corr.",  sitemix  },
    { "Masonry Mortar",  mortar   },
    { "Rebar Tensile",   rebar    },
    { "Brick Grade",     brick    },
    { "Aggr. Grading",   aggrade  },
    { "Stone Grade",     stone    },
    { "Asphalt Content", asphalt  },
    { "Steel Bar Mass",  steelwt  },
    { "Alkali Content",  alkali   },
    { "Volume Method",   volume   },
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
        dtext(COL_X(0), ROW_Y(0), C_BLACK, "Civil Materials");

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
