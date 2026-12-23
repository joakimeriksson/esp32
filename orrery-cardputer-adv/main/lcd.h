/* SPDX-License-Identifier: GPL-3.0-only */
#pragma once
void lcd_init(void);
void lcd_flush(void);                           /* the rows gfx.c changed since the last one */
void lcd_backlight(void);
