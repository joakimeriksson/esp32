/* SPDX-License-Identifier: GPL-3.0-only */
/* M5Stack Cardputer ADV (Stamp-S3A: ESP32-S3FN8, 8 MB flash, no PSRAM). Pins as in M5GFX and M5Unified. */
#pragma once
#define PIN_LCD_SCLK 36
#define PIN_LCD_MOSI 35
#define PIN_LCD_DC   34
#define PIN_LCD_CS   37
#define PIN_LCD_RST  33
#define PIN_LCD_BL   38
#define PIN_I2C_SDA  8                          /* the keyboard's TCA8418 and the ES8311 codec */
#define PIN_I2C_SCL  9
#define PIN_KBD_INT  11
#define PIN_I2S_BCLK 41                         /* also the codec's master clock: it has no other */
#define PIN_I2S_WS   43
#define PIN_I2S_DOUT 42
#define PIN_BTN_G0   0
#define ADDR_TCA8418 0x34
#define ADDR_ES8311  0x18
#define CORE_AUDIO 1                            /* audio and the UI; core 0 takes the jobs render() hands over */
#define CORE_JOBS  0
