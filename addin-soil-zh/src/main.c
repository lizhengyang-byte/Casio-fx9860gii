#include <gint/display.h>
#include <gint/keyboard.h>
#include <gint/keycodes.h>
#include <fxlibc/printf.h>
#include <stdio.h>
#include "ui.h"
#include "programs.h"

/* 土力学程序菜单（中文版）。函数名英文，菜单名中文，计算逻辑与
 * 原 addin-soil 完全一致，仅 UI 文本汉化。 */
static const menu_item_t menu[] = {
    { "土的三相",       soilprop },
    { "阿达堡界限",     plastic  },
    { "击实度",         compact  },
    { "土的分类",       soilcls  },
    { "相对密度",       reldens  },
    { "自重应力",       selfwt   },
    { "基底压力",       baseprs  },
    { "附加应力",       addstr   },
    { "压缩性",         comprs   },
    { "沉降计算",       settle   },
    { "剪切强度",       shear    },
    { "极限平衡",       limiteq  },
    { "承载力",         bearing  },
    { "承载力修正",     bearcorr },
    { "土压力",         earthp   },
    { "分层土压力",     earthlay },
    { "边坡稳定",       slope    },
    { "基础尺寸",       footing  },
    { "Rankine土压力",  rankine  },
};
#define MENU_COUNT ((int)(sizeof(menu) / sizeof(menu[0])))
#define PAGE_SIZE 4   /* 正文区 4 行/页（12x12，每行12px） */

int main(void)
{
    int sel = 0;

    /* fxlibc printf 默认关浮点格式，开启。 */
    __printf_enable_fp();

    for (;;) {
        int top = (sel / PAGE_SIZE) * PAGE_SIZE;

        dclear(C_WHITE);
        /* 标题行 12x12 */
        {
            char tbuf[24];
            snprintf(tbuf, sizeof(tbuf), "土力学 %d/%d",
                     sel / PAGE_SIZE + 1,
                     (MENU_COUNT + PAGE_SIZE - 1) / PAGE_SIZE);
            zh_dtext(0, 0, &g_soil_font, C_BLACK, C_WHITE, tbuf);
        }
        /* 菜单 4 行 12x12，当前项反白 */
        for (int i = 0; i < PAGE_SIZE && top + i < MENU_COUNT; i++) {
            int item = top + i;
            int y = 12 + i * ZH_ROW_H;
            if (item == sel) {
                drect(0, y, 125, y + ZH_ROW_H, C_BLACK);
                zh_dtext(0, y, &g_soil_font, C_WHITE, C_BLACK,
                         menu[item].name);
            } else {
                zh_dtext(0, y, &g_soil_font, C_BLACK, C_WHITE,
                         menu[item].name);
            }
        }
        dupdate();

        key_event_t ev = getkey();
        int k = ev.key;

        if (k == KEY_EXE) {
            menu[sel].func();
        }
        else if (k == KEY_UP) {
            if (sel > 0)
                sel--;
        }
        else if (k == KEY_DOWN) {
            if (sel < MENU_COUNT - 1)
                sel++;
        }
    }
    return 0;
}
