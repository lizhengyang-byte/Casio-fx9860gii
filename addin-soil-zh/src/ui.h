#ifndef SOILZH_UI_H
#define SOILZH_UI_H

#include <gint/display.h>
#include <gint/keyboard.h>
#include <stdbool.h>
#include "font.h"

/* 中文版 UI：正文 12x12（10 字 x 5 行）、标题 16x16（8 字 x 4 行）。
 * 所有中文字符串在渲染时经 g_zh_map 重映射到私用区（见 ui.c zh_dtext）。 */

#define ZH_COLS 10          /* 12px 正文字体每行字数 */
#define ZH_ROW_H 12         /* 正文行高(px) */
#define ZH_ROWS 5           /* 正文可显示行数（64px / 12px = 5） */

#define PI 3.14159265358979323846
#define DEG2RAD (PI / 180.0)
#define RAD2DEG (180.0 / PI)

/* 重映射渲染单行 UTF-8 文本（ASCII 原样、非 ASCII 经 g_zh_map 映射）。
 * f=字体指针（&g_soil_font 正文）。 */
void zh_dtext(int x, int y, const font_t *f,
              color_t fg, color_t bg, const char *utf8);

/* 标题行（16x16 或 12x12，程序页头）。 */
void show_title(const char *title);

/* 数字输入：prompt 自动按 10 列折行（最多 2 行），回显区 9 字符。 */
bool input_number(const char *prompt, double *out);

/* 错误提示后等待：EXE=重新输入，EXIT=返回菜单。 */
bool wait_repeat_or_menu(void);

/* 计算书缓冲与显示。 */
void report_begin(void);
void report_add(const char *fmt, ...);
bool report_show(void);

#endif /* SOILZH_UI_H */
