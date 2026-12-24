/* 双语 UI：中文（12px 正文 + 16px 标题自定义字体）与英文（gint 原生 5x7）。
 * 语言由全局 g_lang 控制，F1 切换。数字输入、菜单、计算书分页全部语言感知。 */
#include <gint/display.h>
#include <gint/keyboard.h>
#include <gint/keycodes.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include "ui.h"

int g_lang = LANG_ZH;

/* 计算书缓冲：56 行 x 40 字节 = 2240 B。折行按码点每帧现算，不占静态内存。 */
#define REPORT_MAX 56
#define REPORT_LEN 40
static char report_buf[REPORT_MAX][REPORT_LEN];
static int report_count = 0;

/* ---- UTF-8 码点工具（中英通用；英文即 ASCII，码点=字节） ---- */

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

/* 中文：把非 ASCII 码点重映射到私用区后渲染（12px 正文）。 */
static void zh_render(const font_t *f, int x, int y,
                      color_t fg, color_t bg, const char *s)
{
    char buf[160];
    int n = 0;
    for (const char *p = s; *p; ) {
        const char *nxt = next_cp(p);
        uint32_t cp = decode_cp(p);
        if (cp < 0x80) {
            for (const char *q = p; q < nxt && n < 156; q++)
                buf[n++] = *q;
        } else if (n + 3 <= 156) {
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

void ui_text(int x, int y, color_t fg, color_t bg, const char *s)
{
    if (g_lang == LANG_EN) {
        dfont(NULL);
        dtext_opt(x, y, fg, bg, DTEXT_LEFT, DTEXT_TOP, s, -1);
    } else {
        zh_render(&g_civ_font12, x, y, fg, bg, s);
    }
}

void ui_title(int x, int y, color_t fg, color_t bg, const char *s)
{
    if (g_lang == LANG_EN) {
        dfont(NULL);
        dtext_opt(x, y, fg, bg, DTEXT_LEFT, DTEXT_TOP, s, -1);
    } else {
        zh_render(&g_civ_font16, x, y, fg, bg, s);
    }
}

void show_title(const char *title)
{
    dclear(C_WHITE);
    ui_title(0, 0, C_BLACK, C_WHITE, title);
    dhline(UI_TITLE_H + 1, C_BLACK);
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

/* 中文：按 cols 列折行渲染。 */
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
        zh_render(f, x, y + rows * UI_ROW_H, fg, bg, seg);
        rows++;
        p = q;
    }
    return rows;
}

bool input_number(const char *prompt, double *out)
{
    const int max = (g_lang == LANG_EN) ? 16 : 9;
    char buf[max + 1];
    memset(buf, 0, sizeof(buf));
    int len = 0;

    for (;;) {
        dclear(C_WHITE);
        if (g_lang == LANG_EN) {
            dfont(NULL);
            dtext_opt(0, 8, C_BLACK, C_WHITE, DTEXT_LEFT, DTEXT_TOP, prompt, -1);
            dtext_opt(0, 24, C_BLACK, C_WHITE, DTEXT_LEFT, DTEXT_TOP, buf, -1);
            dtext_opt(6 * len, 24, C_BLACK, C_WHITE, DTEXT_LEFT, DTEXT_TOP, "_", -1);
            dtext_opt(0, 40, C_BLACK, C_WHITE, DTEXT_LEFT, DTEXT_TOP,
                      "DEL=Del  AC=Clear", -1);
            dtext_opt(0, 48, C_BLACK, C_WHITE, DTEXT_LEFT, DTEXT_TOP,
                      "EXE=OK  EXIT=Back", -1);
        } else {
            zh_wrap(0, 0, &g_civ_font12, C_BLACK, C_WHITE, prompt, UI_COLS, 2);
            ui_text(0, 24, C_BLACK, C_WHITE, buf);
            if (len < max)
                drect(12 * len, 35, 12 * len + 8, 37, C_BLACK);
            ui_text(0, 36, C_BLACK, C_WHITE, L("DEL删 AC清", "DEL=Del AC=Clr"));
            ui_text(0, 48, C_BLACK, C_WHITE, L("EXE确 EXIT返", "EXE=OK EXIT=Back"));
        }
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
                memmove(buf, buf + 1, (size_t)len);
                len--;
                buf[len] = '\0';
            }
            else if (len < max) {
                memmove(buf + 1, buf, (size_t)len + 1);
                buf[0] = '-';
                len++;
            }
        }
        else if (k == KEY_DOT) {
            if (!strchr(buf, '.') && len < max) {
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
            if (d >= 0 && len < max) {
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
    int n = (int)strlen(buf);
    while (n > 0 && ((unsigned char)buf[n - 1] & 0xC0) == 0x80)
        n--;
    buf[n] = 0;
    strcpy(report_buf[report_count], buf);
    report_count++;
}

static int line_rows(const char *s)
{
    int n = cp_count(s);
    int c = UI_COLS;
    return n ? (n + c - 1) / c : 1;
}

static void row_span(int r, const char **start, int *nbytes)
{
    int c = UI_COLS;
    for (int i = 0; i < report_count; i++) {
        const char *s = report_buf[i];
        int rows = line_rows(s);
        if (r < rows) {
            const char *p = s;
            for (int k = 0; k < r * c && *p; k++)
                p = next_cp(p);
            const char *q = p;
            for (int k = 0; k < c && *q; k++)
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
    int track_h = visible * UI_ROW_H;
    int thumb_h = (visible * track_h) / total;
    if (thumb_h < 3)
        thumb_h = 3;
    int thumb_y = top * (track_h - thumb_h) / (total - visible);
    drect(126, thumb_y, 127, thumb_y + thumb_h, C_BLACK);
}

bool report_show(void)
{
    const int VISIBLE = (g_lang == LANG_EN) ? 6 : 4;
    const int FOOTER_Y = (g_lang == LANG_EN) ? 48 : 56;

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
            char seg[3 * UI_COLS + 1];
            memcpy(seg, start, (size_t)nbytes);
            seg[nbytes] = 0;
            ui_text(0, UI_ROW_H * i, C_BLACK, C_WHITE, seg);
        }
        dfont(NULL);
        dtext_opt(0, FOOTER_Y, C_BLACK, C_WHITE, DTEXT_LEFT, DTEXT_TOP,
                  L("UP/DN EXE重算 EXIT菜单", "UP/DN EXE=Again EXIT=Menu"), -1);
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
