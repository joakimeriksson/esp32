/* SPDX-License-Identifier: GPL-3.0-only */
#include <stdlib.h>
#include <string.h>
#include "gfx.h"
#include "font5x7.h"

#define CHUNK 9                                 /* rows an allocation: the heap has room that static data cannot use, in pieces */
static uint8_t *fb[LCD_H];                      /* palette indices: 32 KB where RGB565 would take 64 */
static uint16_t pal[256];
static unsigned n_pal = 1;                      /* 0 is black */
static uint8_t changed[LCD_H];

int gfx_init(void)
{
    for (int y = 0; y < LCD_H; y++) {
        fb[y] = y % CHUNK ? fb[y - 1] + LCD_W : calloc(CHUNK, LCD_W);
        if (!fb[y]) return -1;
        changed[y] = 1;
    }
    return 0;
}

static uint8_t index_of(uint16_t c)
{
    static uint16_t last_c;
    static uint8_t last_i;
    if (c == last_c) return last_i;
    unsigned i = 0;
    while (i < n_pal && pal[i] != c) i++;
    if (i == n_pal) {
        if (n_pal == 256) return 0;             /* (the module names some twenty colours) */
        pal[n_pal++] = c;
    }
    last_c = c; last_i = (uint8_t)i;
    return last_i;
}

void gfx_rect(int32_t x, int32_t y, int32_t w, int32_t h, uint16_t c)
{
    int32_t x1 = x + w, y1 = y + h;
    uint8_t i = index_of(c);
    if (x < 0) x = 0;
    if (y < 0) y = 0;
    if (x1 > LCD_W) x1 = LCD_W;
    if (y1 > LCD_H) y1 = LCD_H;
    if (x >= x1) return;
    for (; y < y1; y++) { memset(&fb[y][x], i, (size_t)(x1 - x)); changed[y] = 1; }
}

static void glyphs(int32_t x, int32_t y, int32_t x_end, const char *s, uint16_t fg)
{
    uint8_t i = index_of(fg);
    for (; *s && x < x_end; s++, x += 6) {
        unsigned ch = (uint8_t)*s;
        const uint8_t *g = FONT5X7[ch < 32 || ch > 126 ? '?' - 32 : ch - 32];
        for (int col = 0; col < 5; col++)
            for (int row = 0; row < 8; row++)
                if (g[col] >> row & 1 && x + col >= 0 && x + col < x_end && y + row >= 0 && y + row < LCD_H)
                    fb[y + row][x + col] = i;
    }
    for (int row = 0; row < 8; row++) if (y + row >= 0 && y + row < LCD_H) changed[y + row] = 1;
}
void gfx_str(int32_t x, int32_t y, const char *s, uint16_t fg) { glyphs(x, y, LCD_W, s, fg); }

void gfx_dot(int32_t x, int32_t y, uint16_t c)
{
    if (x < 0 || y < 0 || x >= LCD_W || y >= LCD_H) return;
    fb[y][x] = index_of(c); changed[y] = 1;
}

static int32_t sy(int32_t y) { return y * LCD_H / 240; }

void gfx_fm1_fill(int32_t x, int32_t y, int32_t w, int32_t h, uint16_t c)
{
    if (w <= 0 || h <= 0) return;
    int32_t y0 = sy(y), y1 = sy(y + h);
    gfx_rect(x, y0, w, y1 > y0 ? y1 - y0 : 1, c);   /* a thin line stays one */
}

void gfx_fm1_text(int32_t x, int32_t y, int32_t w, uint32_t big, const char *s, uint16_t fg, uint32_t center)
{
    if (x < 0 || y < 0 || w <= 0 || x + w > 240 || y + (big ? 32 : 16) > 240) return;   /* as the dock's */
    int32_t tw = (int32_t)strlen(s) * 6 - 1, y0 = (y * LCD_H + 120) / 240;   /* rounded: lines 14 apart stay 8 */
    gfx_rect(x, y0, w, 8, 0);                   /* text paints its own black line */
    glyphs(center && tw < w ? x + (w - tw) / 2 : x, y0, x + w, s, fg);
}

int gfx_dirty(int most, int *y0, int *y1)
{
    int a = 0, b;
    while (a < LCD_H && !changed[a]) a++;
    if (a == LCD_H) return 0;
    for (b = a; b < LCD_H && b - a < most && changed[b]; b++) changed[b] = 0;
    *y0 = a; *y1 = b;
    return 1;
}

void gfx_row(int y, uint8_t out[LCD_W * 2])
{
    for (int x = 0; x < LCD_W; x++) {
        uint16_t c = pal[fb[y][x]];
        out[2 * x] = (uint8_t)(c >> 8); out[2 * x + 1] = (uint8_t)c;
    }
}
