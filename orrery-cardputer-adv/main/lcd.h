/* SPDX-License-Identifier: GPL-3.0-only */
#pragma once
void lcd_init(void);
void lcd_flush(void);                           /* the rows gfx.c changed since the last one */
int lcd_flush_some(void);                       /* 16 of them at the most, 1.5 ms; 0: there were none */
void lcd_backlight(void);
