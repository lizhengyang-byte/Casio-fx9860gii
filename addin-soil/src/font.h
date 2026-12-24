#ifndef SOIL_FONT_H
#define SOIL_FONT_H

#include <gint/display.h>

/* 12x12 等线单色中文/符号字体（由 tools/gen_font.py 自动生成到 font.c）。
 * 用 dfont(&g_soil_font) 设为默认字体。
 *
 * 由于 gint 的 font_t.block_count 是 uint8_t（最多 255 块），而散落的中文
 * 字符各占一块会超限，故所有非 ASCII 字符被重映射到私用区 0xE000.. 这一个
 * 连续块。真实码点 -> 私用区索引的映射见 g_zh_map（升序）。
 * 渲染中文请用 ui.h 里的 zh_text()/zh_print()（它们会做重映射）。 */
extern const font_t g_soil_font;

/* 非 ASCII 字符的反向映射表（真实码点升序），长度 g_zh_count。 */
extern const uint32_t g_zh_map[];
extern const int g_zh_count;

#define ZH_PRIVATE_BASE 0xE000u

#endif /* SOIL_FONT_H */
