#include <gint/display.h>
#include <gint/keyboard.h>
#include <gint/keycodes.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include "ui.h"

/* Max digits in the numeric input buffer (21 cols, leave room for cursor). */
#define MAX_INPUT 16

/* Report buffer. fx-9860GII add-in RAM is tiny, so keep static buffers small:
 * 48 lines x 40 bytes = 1920 B. Row-wrapping is computed per frame instead of
 * being stored in static arrays. */
#define REPORT_MAX 48
#define REPORT_LEN 40
static char report_buf[REPORT_MAX][REPORT_LEN];
static int report_count = 0;

/* Map a keycode to the digit it represents, or -1 if it is not a digit. */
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

/* Parse a plain decimal string (optional leading '-', one '.'). */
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

void show_title(const char *title)
{
    dclear(C_WHITE);
    dtext(COL_X(0), ROW_Y(0), C_BLACK, title);
}

bool input_number(const char *prompt, double *out)
{
    char buf[MAX_INPUT + 1] = "";
    int len = 0;

    for (;;) {
        dclear(C_WHITE);
        dtext(COL_X(0), ROW_Y(1), C_BLACK, prompt);
        dtext(COL_X(0), ROW_Y(3), C_BLACK, buf);
        dtext(COL_X(len), ROW_Y(3), C_BLACK, "_");
        dtext(COL_X(0), ROW_Y(5), C_BLACK, "DEL=Del  AC=Clear");
        dtext(COL_X(0), ROW_Y(6), C_BLACK, "EXE=OK");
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

bool wait_repeat_or_menu(void)
{
    dtext(COL_X(0), ROW_Y(5), C_BLACK, "EXE=Again");
    dtext(COL_X(0), ROW_Y(6), C_BLACK, "EXIT=Menu");
    dupdate();
    for (;;) {
        key_event_t ev = getkey();
        if (ev.key == KEY_EXE)
            return true;
        if (ev.key == KEY_EXIT || ev.key == KEY_MENU)
            return false;
    }
}

void report_begin(void)
{
    report_count = 0;
}

void report_add(const char *fmt, ...)
{
    if (report_count >= REPORT_MAX)
        return;
    va_list args;
    va_start(args, fmt);
    vsnprintf(report_buf[report_count], REPORT_LEN, fmt, args);
    va_end(args);
    report_count++;
}

static void draw_scrollbar(int top, int total, int visible)
{
    if (total <= visible)
        return;
    int track_h = visible * 8;               /* 8 px per row */
    int thumb_h = (visible * track_h) / total;
    if (thumb_h < 3)
        thumb_h = 3;
    int thumb_y = top * (track_h - thumb_h) / (total - visible);
    drect(126, thumb_y, 127, thumb_y + thumb_h, C_BLACK);
}

/* Display rows a logical line occupies after wrapping at COLS (ASCII). */
static int line_rows(const char *s)
{
    int len = (int)strlen(s);
    if (len == 0)
        return 1;
    return (len + COLS - 1) / COLS;
}

/* Byte span of display row r (0-based); computed per frame (no static array). */
static void row_span(int r, const char **start, int *nbytes)
{
    for (int i = 0; i < report_count; i++) {
        const char *s = report_buf[i];
        int rows = line_rows(s);
        if (r < rows) {
            const char *p = s + (size_t)r * COLS;
            int rem = (int)strlen(s) - r * COLS;
            int n = rem < COLS ? rem : COLS;
            if (n < 0)
                n = 0;
            *start = p;
            *nbytes = n;
            return;
        }
        r -= rows;
    }
    *start = "";
    *nbytes = 0;
}

bool report_show(void)
{
    const int VISIBLE = 6;   /* content rows 0..5; hints on rows 6..7 */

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
            dtext_opt(COL_X(0), ROW_Y(i), C_BLACK, C_WHITE,
                      DTEXT_LEFT, DTEXT_TOP, start, nbytes);
        }
        dtext(COL_X(0), ROW_Y(6), C_BLACK, "UP/DN=Scroll");
        dtext(COL_X(0), ROW_Y(7), C_BLACK, "EXE=Again EXIT=Menu");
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
