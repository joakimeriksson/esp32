/* SPDX-License-Identifier: GPL-3.0-only */
/* The ST7789V2, 240 x 135 on its side, at 40 MHz. */
#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/gpio.h"
#include "driver/spi_master.h"
#include "esp_attr.h"
#include "board.h"
#include "gfx.h"
#include "lcd.h"

#define X0 40                                   /* the glass in the controller's 320 x 240 */
#define Y0 53
#define STRIP 8                                 /* rows a transfer */
static spi_device_handle_t dev;
static DMA_ATTR uint8_t strip[STRIP * LCD_W * 2];

static void send(int dc, const void *p, size_t n)
{
    if (!n) return;
    spi_transaction_t t = {.length = 8 * n};
    if (n <= 4) { t.flags = SPI_TRANS_USE_TXDATA; memcpy(t.tx_data, p, n); }
    else t.tx_buffer = p;
    gpio_set_level(PIN_LCD_DC, dc);
    if (n <= 16) ESP_ERROR_CHECK(spi_device_polling_transmit(dev, &t));
    else ESP_ERROR_CHECK(spi_device_transmit(dev, &t));
}
static void cmd(uint8_t c, const void *arg, size_t n) { send(0, &c, 1); send(1, arg, n); }
static void window(int x0, int x1, int y0, int y1)   /* the ends included */
{
    uint8_t x[4] = {(uint8_t)(x0 >> 8), (uint8_t)x0, (uint8_t)(x1 >> 8), (uint8_t)x1};
    uint8_t y[4] = {(uint8_t)(y0 >> 8), (uint8_t)y0, (uint8_t)(y1 >> 8), (uint8_t)y1};
    cmd(0x2a, x, 4);
    cmd(0x2b, y, 4);
}

void lcd_init(void)
{
    gpio_config_t io = {.pin_bit_mask = 1ull << PIN_LCD_DC | 1ull << PIN_LCD_RST | 1ull << PIN_LCD_BL, .mode = GPIO_MODE_OUTPUT};
    ESP_ERROR_CHECK(gpio_config(&io));
    gpio_set_level(PIN_LCD_BL, 0);
    gpio_set_level(PIN_LCD_RST, 0);
    vTaskDelay(pdMS_TO_TICKS(10));
    gpio_set_level(PIN_LCD_RST, 1);
    vTaskDelay(pdMS_TO_TICKS(120));
    spi_bus_config_t bus = {.sclk_io_num = PIN_LCD_SCLK, .mosi_io_num = PIN_LCD_MOSI, .miso_io_num = -1,
                            .quadwp_io_num = -1, .quadhd_io_num = -1, .max_transfer_sz = sizeof strip};
    spi_device_interface_config_t d = {.clock_speed_hz = 40 * 1000 * 1000, .mode = 0, .spics_io_num = PIN_LCD_CS, .queue_size = 1};
    ESP_ERROR_CHECK(spi_bus_initialize(SPI2_HOST, &bus, SPI_DMA_CH_AUTO));
    ESP_ERROR_CHECK(spi_bus_add_device(SPI2_HOST, &d, &dev));
    cmd(0x11, 0, 0);                            /* out of sleep */
    vTaskDelay(pdMS_TO_TICKS(120));
    cmd(0x3a, (uint8_t[]){0x55}, 1);            /* RGB565 */
    cmd(0x36, (uint8_t[]){0x68}, 1);            /* on its side; the panel's order is BGR */
    cmd(0x21, 0, 0);                            /* inverted, as the glass needs */
    cmd(0x29, 0, 0);
}
void lcd_backlight(void) { gpio_set_level(PIN_LCD_BL, 1); }

static int flush(int most)
{
    int y0, y1;
    if (!gfx_dirty(most, &y0, &y1)) return 0;
    window(X0, X0 + LCD_W - 1, Y0 + y0, Y0 + y1 - 1);
    cmd(0x2c, 0, 0);
    while (y0 < y1) {
        int n = 0;
        for (; n < STRIP && y0 < y1; n++, y0++) gfx_row(y0, strip + n * LCD_W * 2);
        send(1, strip, (size_t)n * LCD_W * 2);
    }
    return 1;
}
void lcd_flush(void) { while (flush(LCD_H)) { } }
int lcd_flush_some(void) { return flush(2 * STRIP); }
