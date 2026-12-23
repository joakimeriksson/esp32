/* SPDX-License-Identifier: GPL-3.0-only */
/* The keyboard: a TCA8418 that scans and debounces by itself and queues ten key events; its INT line is low while any wait. */
#include "driver/gpio.h"
#include "esp_log.h"
#include "board.h"
#include "kbd.h"
#include "keymap.h"

enum { CFG = 0x01, INT_STAT = 0x02, KEY_EVENT = 0x04, KP_GPIO1 = 0x1d, KP_GPIO2 = 0x1e, KP_GPIO3 = 0x1f };
static i2c_master_dev_handle_t dev;

static esp_err_t wr(uint8_t reg, uint8_t v) { return i2c_master_transmit(dev, (uint8_t[]){reg, v}, 2, 20); }
static int rd(uint8_t reg)
{
    uint8_t v;
    return i2c_master_transmit_receive(dev, &reg, 1, &v, 1, 20) == ESP_OK ? v : -1;
}

void kbd_init(i2c_master_bus_handle_t bus)
{
    i2c_device_config_t c = {.dev_addr_length = I2C_ADDR_BIT_LEN_7, .device_address = ADDR_TCA8418, .scl_speed_hz = 400000};
    gpio_config_t io = {.pin_bit_mask = 1ull << PIN_KBD_INT, .mode = GPIO_MODE_INPUT, .pull_up_en = GPIO_PULLUP_ENABLE};
    ESP_ERROR_CHECK(gpio_config(&io));
    ESP_ERROR_CHECK(i2c_master_bus_add_device(bus, &c, &dev));
    esp_err_t e = wr(KP_GPIO1, 0x7f);           /* rows 0..6, columns 0..7 are the matrix */
    if (e == ESP_OK) e = wr(KP_GPIO2, 0xff);
    if (e == ESP_OK) e = wr(KP_GPIO3, 0x00);
    if (e != ESP_OK) { ESP_LOGE("kbd", "no TCA8418: is this a Cardputer ADV?"); return; }
    for (int i = 0; i < 16 && rd(KEY_EVENT) > 0; i++) { }
    wr(INT_STAT, 0x1f);
    wr(CFG, 0x01);                              /* key events pull INT low */
}

int kbd_event(int *row, int *col, int *down)
{
    while (!gpio_get_level(PIN_KBD_INT)) {
        int e = rd(KEY_EVENT);
        if (e < 0) return 0;                    /* the bus: again on the next pass */
        if (e == 0) { wr(INT_STAT, 0x1f); return 0; }   /* the queue is empty: let INT go (it stays low if one came since) */
        if (keymap_decode((uint8_t)e, row, col, down)) return 1;
    }
    return 0;
}
