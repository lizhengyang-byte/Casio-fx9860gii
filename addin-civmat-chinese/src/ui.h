#ifndef CIVMAT_ZH_UI_H
#define CIVMAT_ZH_UI_H

#include <gint/display.h>
#include <gint/keyboard.h>
#include <stdbool.h>
#include "font.h"

/* 语言：中文（默认） / 英文。F1 在菜单内切换。 */
#define LANG_ZH 0
#define LANG_EN 1
extern int g_lang;

/* 按当前语言取字符串（中文 / 英文）。 */
#define L(zh, en) ((g_lang) == LANG_EN ? (en) : (zh))

/* 当前语言的文本网格参数。
 * 中文：正文 12x12（10 字/行）、标题 16x16（8 字/行）。
 * 英文：gint 原生 5x7（21 字/行、8 行）。 */
#define UI_COLS    ((g_lang) == LANG_EN ? 21 : 10)
#define UI_ROW_H   ((g_lang) == LANG_EN ? 8 : 12)
#define UI_TITLE_H ((g_lang) == LANG_EN ? 8 : 16)

/* 绘制一行正文（中文走 12px 重映射字体，英文走原生 5x7）。 */
void ui_text(int x, int y, color_t fg, color_t bg, const char *s);

/* 绘制一行标题（中文走 16px 字体，英文走原生 5x7）。 */
void ui_title(int x, int y, color_t fg, color_t bg, const char *s);

/* 程序页头：标题 + 分隔线，语言感知。 */
void show_title(const char *title);

/* 数字输入：prompt 自动按当前语言折行，语言感知提示与回显。 */
bool input_number(const char *prompt, double *out);

/* 计算书缓冲与显示。 */
void report_begin(void);
void report_add(const char *fmt, ...);
bool report_show(void);

#endif /* CIVMAT_ZH_UI_H */
