/* 中文版 UI：12px 正文 + 16x16 标题渲染、数字输入、计算书分页显示 */
#include <gint/display.h>
#include <gint/keyboard.h>
#include <gint/keycodes.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include "ui.h"

/* 数字输入缓冲最大字符数（12px 每字符 12px，9 字符 + 光标 = 120px）。 */
#define MAX_INPUT 9

/* 计算书缓冲：48 行 x 40 字节 = 1920 B（RAM 预算与英文版一致）。
 * 折行按码点数每帧现算，不占静态内存。 */
#define REPORT_MAX 48
#define REPORT_LEN 40
static char report_buf[REPORT_MAX][REPORT_LEN];
static int report_count = 0;

/* ---- UTF-8 码点工具 ---- */

static const char *next_cp(const char *s)
{
    const unsigned char c = (unsigned char)*s;
    if (c < 0x80)      return s + 1;
    if ((c & 0xE0) == 0xC0) return s + 2;
    if ((c & 0xF0) == 0xE0) return s + 3;
    if ((c & 0xF8) == 0xF0) return s + 4;
    return s + 1;
}

static int cp_count(const char *s)
{
    int n = 0;
    while (*s) { s = next_cp(s); n++; }
    return n;
}

static uint32_t decode_cp(const char *s)
{
    const unsigned char *p = (const unsigned char *)s;
    if (p[0] < 0x80) return p[0];
    if ((p[0] & 0xE0) == 0xC0)
        return ((uint32_t)(p[0] & 0x1F) << 6) | (p[1] & 0x3F);
    return ((uint32_t)(p[0] & 0x0F) << 12)
         | ((uint32_t)(p[1] & 0x3F) << 6) | (p[2] & 0x3F);
}

/* 在 g_zh_map（升序）中二分查找真实码点，返回私用区索引，-1=不存在。 */
static int zh_index(uint32_t cp)
{
    int lo = 0, hi = g_zh_count - 1;
    while (lo <= hi) {
        int mid = (lo + hi) / 2;
        if (g_zh_map[mid] == cp) return mid;
        if (g_zh_map[mid] < cp)  lo = mid + 1;
        else                     hi = mid - 1;
    }
    return -1;
}

static void encode_cp(uint32_t cp, char *out)
{
    out[0] = (char)(0xE0 | (cp >> 12));
    out[1] = (char)(0x80 | ((cp >> 6) & 0x3F));
    out[2] = (char)(0x80 | (cp & 0x3F));
}

/* 重映射渲染单行：ASCII 原样输出，非 ASCII 经 g_zh_map 映射到私用区。
 * 输入行长受栈缓冲 128B 限制（菜单 10 字 / 提示 20 字 / 报告行 13 字内均安全）。 */
void zh_dtext(int x, int y, const font_t *f,
              color_t fg, color_t bg, const char *s)
{
    char buf[128];
    int n = 0;
    for (const char *p = s; *p; ) {
        const char *nxt = next_cp(p);
        uint32_t cp = decode_cp(p);
        if (cp < 0x80) {
            for (const char *q = p; q < nxt && n < 118; q++)
                buf[n++] = *q;
        } else if (n + 3 <= 118) {
            int idx = zh_index(cp);
            if (idx >= 0) {
                encode_cp(ZH_PRIVATE_BASE + (uint32_t)idx, buf + n);
                n += 3;
            } else {
                buf[n++] = '?';
            }
        }
        p = nxt;
    }
    buf[n] = 0;
    dfont((font_t *)f);
    dtext_opt(x, y, fg, bg, DTEXT_LEFT, DTEXT_TOP, buf, -1);
}

/* 按 cols 列折行渲染（最多 max_rows 行），返回占用的行数。 */
static int zh_wrap(int x, int y, const font_t *f,
                   color_t fg, color_t bg, const char *s,
                   int cols, int max_rows)
{
    int rows = 0;
    const char *p = s;
    while (*p && rows < max_rows) {
        const char *q = p;
        for (int k = 0; k < cols && *q; k++) q = next_cp(q);
        char seg[64];
        int n = 0;
        for (const char *t = p; t < q && n < 60; t++) seg[n++] = *t;
        seg[n] = 0;
        zh_dtext(x, y + rows * ZH_ROW_H, f, fg, bg, seg);
        rows++;
        p = q;
    }
    return rows;
}

/* ---- 标题 ---- */

void show_title(const char *title)
{
    dclear(C_WHITE);
    zh_dtext(0, 0, &g_soil_font, C_BLACK, C_WHITE, title);
}

/* 错误提示后等待：EXE=重新输入，EXIT=返回菜单。 */
bool wait_repeat_or_menu(void)
{
    dfont(NULL);
    dtext(0, 56, C_BLACK, "EXE=重输 EXIT=菜单");
    dupdate();
    for (;;) {
        key_event_t ev = getkey();
        if (ev.key == KEY_EXE)
            return true;
        if (ev.key == KEY_EXIT || ev.key == KEY_MENU)
            return false;
    }
}

/* ---- 数字输入 ---- */

static int key_digit(int k)
{
    switch (k) {
    case KEY_0: return 0;
    case KEY_1: return 1;
    case KEY_2: return 2;
    case KEY_3: return 3;
    case KEY_4: return 4;
    case KEY_5: return 5;
    case KEY_6: return 6;
    case KEY_7: return 7;
    case KEY_8: return 8;
    case KEY_9: return 9;
    default: return -1;
    }
}

static double parse_number(const char *s)
{
    double v = 0.0, frac = 0.0, place = 0.1;
    bool neg = false, dot = false;

    if (*s == '-') { neg = true; s++; }
    while (*s) {
        char c = *s++;
        if (c == '.') { dot = true; continue; }
        if (c < '0' || c > '9') continue;
        int d = c - '0';
        if (dot) { frac += d * place; place *= 0.1; }
        else v = v * 10.0 + d;
    }
    v += frac;
    return neg ? -v : v;
}

bool input_number(const char *prompt, double *out)
{
    char buf[MAX_INPUT + 1] = "";
    int len = 0;

    for (;;) {
        dclear(C_WHITE);
        /* 提示折行（最多 2 行），输入回显固定第 3 行 */
        zh_wrap(0, 0, &g_soil_font, C_BLACK, C_WHITE, prompt, ZH_COLS, 2);
        zh_dtext(0, 24, &g_soil_font, C_BLACK, C_WHITE, buf);
        if (len < MAX_INPUT)
            drect(12 * len, 35, 12 * len + 8, 37, C_BLACK);   /* 光标 */
        zh_dtext(0, 36, &g_soil_font, C_BLACK, C_WHITE, "DEL删AC清");
        zh_dtext(0, 48, &g_soil_font, C_BLACK, C_WHITE, "EXE确EXIT返");
        dupdate();

        key_event_t ev = getkey();
        int k = ev.key;

        if (k == KEY_EXIT)
            return false;

        if (k == KEY_EXE) {
            *out = (len > 0) ? parse_number(buf) : 0.0;
            return true;
        }

        if (k == KEY_ACON) {
            buf[0] = '\0';
            len = 0;
        }
        else if (k == KEY_DEL) {
            if (len > 0)
                buf[--len] = '\0';
        }
        else if (k == KEY_NEG) {
            if (len > 0 && buf[0] == '-') {
                memmove(buf, buf + 1, len);
                len--;
                buf[len] = '\0';
            }
            else if (len < MAX_INPUT) {
                memmove(buf + 1, buf, len + 1);
                buf[0] = '-';
                len++;
            }
        }
        else if (k == KEY_DOT) {
            if (!strchr(buf, '.') && len < MAX_INPUT) {
                if (len == 0) {
                    buf[len++] = '0';
                    buf[len] = '\0';
                }
                buf[len++] = '.';
                buf[len] = '\0';
            }
        }
        else {
            int d = key_digit(k);
            if (d >= 0 && len < MAX_INPUT) {
                buf[len++] = (char)('0' + d);
                buf[len] = '\0';
            }
        }
    }
}

/* ---- 计算书 ---- */

void report_begin(void)
{
    report_count = 0;
}

void report_add(const char *fmt, ...)
{
    if (report_count >= REPORT_MAX)
        return;
    char buf[REPORT_LEN + 1];
    va_list args;
    va_start(args, fmt);
    vsnprintf(buf, sizeof(buf), fmt, args);
    va_end(args);
    /* 截断保护：回退到完整 UTF-8 码点边界 */
    int n = (int)strlen(buf);
    while (n > 0 && ((unsigned char)buf[n - 1] & 0xC0) == 0x80)
        n--;
    buf[n] = 0;
    strcpy(report_buf[report_count], buf);
    report_count++;
}

/* 一逻辑行在 10 列宽下占几个显示行（按码点数）。 */
static int line_rows(const char *s)
{
    int n = cp_count(s);
    return n ? (n + ZH_COLS - 1) / ZH_COLS : 1;
}

/* 显示行 r 落在哪条逻辑行的哪个码点区间（按字节返回切片）。 */
static void row_span(int r, const char **start, int *nbytes)
{
    for (int i = 0; i < report_count; i++) {
        const char *s = report_buf[i];
        int rows = line_rows(s);
        if (r < rows) {
            const char *p = s;
            for (int k = 0; k < r * ZH_COLS && *p; k++)
                p = next_cp(p);
            const char *q = p;
            for (int k = 0; k < ZH_COLS && *q; k++)
                q = next_cp(q);
            *start = p;
            *nbytes = (int)(q - p);
            return;
        }
        r -= rows;
    }
    *start = "";
    *nbytes = 0;
}

static void draw_scrollbar(int top, int total, int visible)
{
    if (total <= visible)
        return;
    int track_h = visible * ZH_ROW_H;
    int thumb_h = (visible * track_h) / total;
    if (thumb_h < 3)
        thumb_h = 3;
    int thumb_y = top * (track_h - thumb_h) / (total - visible);
    drect(126, thumb_y, 127, thumb_y + thumb_h, C_BLACK);
}

bool report_show(void)
{
    const int VISIBLE = 4;   /* 正文 4 行 x 12px = 48px，底部提示 5x7 一行 */

    int nr = 0;
    for (int i = 0; i < report_count; i++)
        nr += line_rows(report_buf[i]);

    int top = 0;
    for (;;) {
        dclear(C_WHITE);
        for (int i = 0; i < VISIBLE && top + i < nr; i++) {
            const char *start;
            int nbytes;
            row_span(top + i, &start, &nbytes);
            char seg[3 * ZH_COLS + 1];
            memcpy(seg, start, (size_t)nbytes);
            seg[nbytes] = 0;
            zh_dtext(0, ZH_ROW_H * i, &g_soil_font, C_BLACK, C_WHITE, seg);
        }
        /* 底部提示用系统 5x7 字体（21 字符 x 6px = 126px，一行放下） */
        dfont(NULL);
        dtext(0, 56, C_BLACK, "UP/DN EXE=Again EXIT=Menu");
        draw_scrollbar(top, nr, VISIBLE);
        dupdate();

        key_event_t ev = getkey();
        int k = ev.key;

        if (k == KEY_EXE)
            return true;
        if (k == KEY_EXIT || k == KEY_MENU)
            return false;
        if (k == KEY_UP && top > 0)
            top--;
        if (k == KEY_DOWN && top < nr - VISIBLE)
            top++;
    }
}
