/* SPDX-License-Identifier: GPL-3.0-only */
/* A 240 x 135 frame of palette indices, and the FM-1's 240 x 240 screen put on it. */
#pragma once
#include <stdint.h>
#define LCD_W 240
#define LCD_H 135
int gfx_init(void);                             /* 0: ready; before anything is drawn */
/* the module's coordinates: x as it is, y by 135/240; its 16-pixel text becomes the 5x7 font, so nothing is resampled */
void gfx_fm1_fill(int32_t x, int32_t y, int32_t w, int32_t h, uint16_t c);
void gfx_fm1_text(int32_t x, int32_t y, int32_t w, uint32_t big, const char *s, uint16_t fg, uint32_t center);
/* the screen's own */
void gfx_rect(int32_t x, int32_t y, int32_t w, int32_t h, uint16_t c);
void gfx_str(int32_t x, int32_t y, const char *s, uint16_t fg);
void gfx_dot(int32_t x, int32_t y, uint16_t c);
/* the next run of changed rows, `most` at the most, taken as sent: 0 none */
int gfx_dirty(int most, int *y0, int *y1);
/* row y as the panel takes it: RGB565, high byte first */
void gfx_row(int y, uint8_t out[LCD_W * 2]);
