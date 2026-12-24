#ifndef CIVMAT_ZH_FONT_H
#define CIVMAT_ZH_FONT_H

#include <gint/display.h>

/* 由 tools/gen_font.py 生成（font.c）：
 * 正文 12x12、标题 16x16，两套共用 g_civ_blocks 与 g_zh_map。 */
extern const font_t g_civ_font12;
extern const font_t g_civ_font16;

/* 非 ASCII 字符的反向映射表：真实码点升序 -> 私用区 0xE000+idx。 */
extern const uint32_t g_zh_map[];
extern const int g_zh_count;

#define ZH_PRIVATE_BASE 0xE000   /* 非 ASCII 码点重映射到的私用区起点 */

#endif /* CIVMAT_ZH_FONT_H */
