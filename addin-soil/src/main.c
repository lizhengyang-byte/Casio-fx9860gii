#include <gint/display.h>
#include <gint/keyboard.h>
#include <gint/keycodes.h>
#include <fxlibc/printf.h>
#include "ui.h"
#include "programs.h"

/* 15 soil mechanics programs, in textbook chapter order. */
static const menu_item_t menu[] = {
    { "Soil Phase",       soilprop },
    { "Atterberg Limits", plastic  },
    { "Compaction",       compact  },
    { "Soil Class",       soilcls  },
    { "Rel. Density",     reldens  },
    { "Self Weight",      selfwt   },
    { "Base Pressure",    baseprs  },
    { "Add. Stress",      addstr   },
    { "Compressibility",  comprs   },
    { "Settlement",       settle   },
    { "Shear Strength",   shear    },
    { "Limit Equil.",     limiteq  },
    { "Bearing Cap.",     bearing  },
    { "Bearing Corr.",    bearcorr },
    { "Earth Pressure",   earthp   },
    { "Layered Earth",    earthlay },
    { "Slope Stability",  slope    },
    { "Footing Size",     footing  },
};
#define MENU_COUNT ((int)(sizeof(menu) / sizeof(menu[0])))

int main(void)
{
    int sel = 0;   /* selected item */
    int top = 0;   /* first visible item */

    /*
     * fxlibc's printf has floating-point formats disabled by default
     * (to save ~10-15 KiB). All numeric output uses "%f", so enable it once,
     * up front, for every program path. Without this the device prints empty
     * or garbage strings for floats.
     */
    __printf_enable_fp();

    for (;;) {
        dclear(C_WHITE);
        dtext(COL_X(0), ROW_Y(0), C_BLACK, "Soil Mechanics");

        /* 5 visible items on rows 1..5 */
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
