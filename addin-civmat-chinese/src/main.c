#include <gint/display.h>
#include <gint/keyboard.h>
#include <gint/keycodes.h>
#include <fxlibc/printf.h>
#include <stdio.h>
#include "ui.h"
#include "programs.h"

/* 16 个土木工程材料程序（教材章节序），中英双语菜单名。 */
static const menu_item_t menu[] = {
    { "砂细度模数",   "Sand Fineness",   finemod  },
    { "混凝土配合比", "Concrete Mix",    mixratio },
    { "材料性质换算", "Material Prop.",  matprop  },
    { "水泥强度参数", "Cement Strength", cemstr   },
    { "水泥等级评定", "Cement Grade",    cemqual  },
    { "混凝土强度评定", "Concrete Grade", concqual },
    { "施工配合比换算", "Site Mix Corr.", sitemix  },
    { "砌筑砂浆配合比", "Masonry Mortar", mortar   },
    { "钢筋拉伸试验", "Rebar Tensile",   rebar    },
    { "砖强度等级",   "Brick Grade",     brick    },
    { "骨料级配",     "Aggr. Grading",   aggrade  },
    { "石材强度等级", "Stone Grade",     stone    },
    { "沥青含量换算", "Asphalt Content", asphalt  },
    { "钢筋理论质量", "Steel Bar Mass",  steelwt  },
    { "混凝土总碱量", "Alkali Content",  alkali   },
    { "体积法校核",   "Volume Method",   volume   },
};
#define MENU_COUNT ((int)(sizeof(menu) / sizeof(menu[0])))

int main(void)
{
    int sel = 0;

    __printf_enable_fp();

    for (;;) {
        const int page = (g_lang == LANG_EN) ? 5 : 4;
        const int top = (sel / page) * page;
        int pages = (MENU_COUNT + page - 1) / page;

        dclear(C_WHITE);
        if (g_lang == LANG_EN) {
            ui_title(0, 0, C_BLACK, C_WHITE, "Civil Materials");
            for (int i = 0; i < page && top + i < MENU_COUNT; i++) {
                int item = top + i;
                int y = 8 + i * 8;
                if (item == sel) {
                    drect(0, y, 125, y + 8, C_BLACK);
                    ui_text(0, y, C_WHITE, C_BLACK, menu[item].name_en);
                } else {
                    ui_text(0, y, C_BLACK, C_WHITE, menu[item].name_en);
                }
            }
            ui_text(0, 48, C_BLACK, C_WHITE, "UP/DN=Select  F1=中文");
            ui_text(0, 56, C_BLACK, C_WHITE, "EXE=Run  EXIT=Menu");
        } else {
            char tbuf[32];
            snprintf(tbuf, sizeof(tbuf), "土木材料 %d/%d",
                     sel / page + 1, pages);
            ui_title(0, 0, C_BLACK, C_WHITE, tbuf);
            for (int i = 0; i < page && top + i < MENU_COUNT; i++) {
                int item = top + i;
                int y = 16 + i * 12;
                if (item == sel) {
                    drect(0, y, 125, y + 12, C_BLACK);
                    ui_text(0, y, C_WHITE, C_BLACK, menu[item].name_zh);
                } else {
                    ui_text(0, y, C_BLACK, C_WHITE, menu[item].name_zh);
                }
            }
            ui_text(0, 52, C_BLACK, C_WHITE, "F1=EN");
        }
        dupdate();

        key_event_t ev = getkey();
        int k = ev.key;

        if (k == KEY_EXE) {
            menu[sel].func();
        }
        else if (k == KEY_F1) {
            g_lang = (g_lang == LANG_EN) ? LANG_ZH : LANG_EN;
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
