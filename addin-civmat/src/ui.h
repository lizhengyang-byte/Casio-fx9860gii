#ifndef SOIL_UI_H
#define SOIL_UI_H

#include <stdbool.h>

/*
 * Shared UI helpers for the SOIL add-in.
 *
 * fx-9860GII screen is 128x64 monochrome. Uses gint's native 5x7 monospace
 * font, so the text grid is 21 columns x 8 rows (6 px per char, 8 px per
 * line). All UI text and the calculation report are plain English/ASCII;
 * there is no custom font, no Chinese, no Greek or Unicode math symbols.
 */

#define COLS 21
#define ROWS 8

#define ROW_Y(r) (8 * (r))    /* text row r (0..7) -> y pixel */
#define COL_X(c) (6 * (c))    /* text col c (0..20) -> x pixel */

#define PI 3.14159265358979323846
#define DEG2RAD (PI / 180.0)
#define RAD2DEG (180.0 / PI)

/* Clear screen and print one title line. */
void show_title(const char *title);

/*
 * Read one decimal number.
 *   0-9 digits, '.' decimal point, '(-)' sign toggle, DEL backspace,
 *   AC clear, EXE confirm. Returns false if EXIT is pressed (back to menu).
 */
bool input_number(const char *prompt, double *out);

/* Show a hint line and wait. EXE=true (recalc), EXIT/MENU=false (menu). */
bool wait_repeat_or_menu(void);

/* ---- Step-by-step report buffer and viewer ---- */

/* Start a new report (clear buffer). */
void report_begin(void);

/* Append one line (printf format, ASCII, may contain %f/%d/%s). */
void report_add(const char *fmt, ...);

/* Show the report with up/down scrolling; EXE=true (recalc), EXIT=false. */
bool report_show(void);

#endif /* SOIL_UI_H */
