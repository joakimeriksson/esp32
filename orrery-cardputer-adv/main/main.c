/* SPDX-License-Identifier: GPL-3.0-only */
/* ORRERY on the M5Stack Cardputer ADV: a host for one fm1-dock module (hb_module.h) in place of the FM-1's dock.
 * The UI task here is the dock's main loop: keys to ui(), then draw(), which also runs the band's slow half. */
#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/gpio.h"
#include "esp_cpu.h"
#include "esp_heap_caps.h"
#include "esp_log.h"
#include "esp_random.h"
#include "esp_timer.h"
#include "audio.h"
#include "board.h"
#include "gfx.h"
#include "kbd.h"
#include "keymap.h"
#include "lcd.h"
#include "saver.h"
#include "store.h"

static const char *TAG = "orrery";
extern const hb_module_t orrery_module;
static const hb_module_t *const M = &orrery_module;

/* ---- what the module asks of its host */
static enum { PAGE, MAP, PLANETS } shows;       /* but for PAGE the module runs on and its drawing does not show */
static uint32_t touched;                        /* when a key or G0 was last pressed */
#define PLANETS_AFTER 60000u                    /* ms without one */
#define PLANETS_EVERY 50u                       /* ms a frame */
static uint32_t h_ms(void) { return (uint32_t)(esp_timer_get_time() / 1000); }
static uint32_t h_ticks(void) { return esp_cpu_get_cycle_count(); }   /* (each core's own: the module only takes differences on one) */
static void h_log(const char *s) { ESP_LOGI(TAG, "%s", s); }
static void h_log_u32(const char *s, uint32_t v) { ESP_LOGI(TAG, "%s %08lx", s, (unsigned long)v); }
static void h_fill(int32_t x, int32_t y, int32_t w, int32_t h, uint16_t c) { if (shows == PAGE) gfx_fm1_fill(x, y, w, h, c); }
static void h_text(int32_t x, int32_t y, int32_t w, uint32_t big, const char *s, uint16_t fg, uint32_t center)
{
    if (shows == PAGE) gfx_fm1_text(x, y, w, big, s, fg, center);
}
static void h_led(uint32_t id, uint32_t on) { }   /* the Cardputer's keys have no lights */
static void h_key_base(uint32_t n) { }
static const hb_host_t HOST = {                 /* what ORRERY uses; the rest it never calls */
    .abi = HB_ABI, .size = sizeof(hb_host_t), .board = HB_BOARD_FM1,
    .ms = h_ms, .ticks = h_ticks, .log = h_log, .log_u32 = h_log_u32, .fill = h_fill, .text = h_text, .led = h_led,
    .rand = esp_random, .load = store_load, .save = store_save, .bank_load_n = store_bank_load,
    .bank_save_n = store_bank_save, .c1_run = job_run, .c1_wait = job_wait, .key_base = h_key_base,
};

/* ---- the keys */
#define REPEAT_AFTER 350u                       /* ms an encoder key is held before it turns on by itself */
#define REPEAT_EVERY 70u
static int volume = 14;
static uint32_t volume_shown;                   /* until this ms; 0 not */
static struct { key_action_t a; uint32_t since, next; } turning;   /* the encoder key held, the last one pressed */

static void turn(key_action_t a, int clicks)
{
    if (a.kind == K_ENC) M->ui(HB_EV_ENC | a.id, a.dir * clicks);
    else {
        volume += a.dir;
        volume = volume < 0 ? 0 : volume > VOLUME_MAX ? VOLUME_MAX : volume;
        audio_set_volume(volume);
        store_set_volume(volume);
        volume_shown = h_ms() + 1200u;
    }
}
static void key(int row, int col, int down)
{
    key_action_t a = KEYMAP[row][col];
    switch (a.kind) {
    case K_NOTE: M->ui((down ? HB_EV_KEY_DOWN : HB_EV_KEY_UP) | a.id, 0); break;   /* (0: the keys sense no force) */
    case K_BTN: M->ui((down ? HB_EV_BTN_DOWN : HB_EV_BTN_UP) | a.id, 0); break;
    case K_ENC: case K_VOL:
        if (down) { turn(a, 1); turning.a = a; turning.since = h_ms(); turning.next = turning.since + REPEAT_AFTER; }
        else if (turning.a.kind == a.kind && turning.a.id == a.id && turning.a.dir == a.dir) turning.a.kind = K_NONE;
        break;
    default: break;
    }
}
static void repeat(void)
{
    uint32_t now = h_ms();
    if (turning.a.kind == K_NONE || (int32_t)(now - turning.next) < 0) return;
    bool knob = turning.a.kind == K_ENC && turning.a.id >= HB_ENC_KNOB1 && turning.a.id <= HB_ENC_KNOB4;
    turn(turning.a, knob && now - turning.since > 1500u ? 4 : 1);
    turning.next = now + (knob || turning.a.kind == K_VOL ? REPEAT_EVERY : 3u * REPEAT_EVERY);   /* lists: slower */
}
static bool g0_pressed(void)
{
    static int was = 1;
    static uint32_t at;
    int now = gpio_get_level(PIN_BTN_G0);
    if (now == was || h_ms() - at < 30u) return false;
    was = now; at = h_ms();
    return !now;
}

/* ---- what the host draws over the module's screen */
static void draw_volume(void)
{
    char t[16];
    gfx_rect(40, 56, 160, 24, HB_RGB(255, 150, 60));
    gfx_rect(41, 57, 158, 22, 0);
    snprintf(t, sizeof t, "VOLUME %d", volume);
    gfx_str(46, 60, t, 0xffff);
    gfx_rect(46, 71, 148, 4, HB_RGB(50, 46, 40));
    gfx_rect(46, 71, 148 * volume / VOLUME_MAX, 4, HB_RGB(255, 150, 60));
}
static void draw_load(void)
{
    char t[40];
    int worst, mean = audio_load(&worst);
    snprintf(t, sizeof t, "CPU %d%%, WORST %d%%", mean, worst);
    gfx_rect(110, 13, 130, 8, 0);
    gfx_str(110, 13, t, HB_RGB(110, 110, 110));
}

static void ui_loop(void *unused)
{
    uint32_t second = 0, frame = 0;
    bool sending = false;                       /* a frame of the planets is drawn, and on its way to the panel */
    touched = h_ms();
    M->draw(1);
    lcd_flush();
    lcd_backlight();
    for (;;) {
        int row, col, down;
        bool full = false;
        while (kbd_event(&row, &col, &down)) {   /* a key brings the page back, and does what it does */
            touched = h_ms();
            if (shows == PLANETS && down) { shows = PAGE; full = true; }
            key(row, col, down);
        }
        repeat();
        if (turning.a.kind != K_NONE) touched = h_ms();
        if (g0_pressed()) {                     /* the page, the key map, the planets, the page */
            touched = h_ms();
            shows = shows == PAGE ? MAP : shows == MAP ? PLANETS : PAGE;
            if (shows == MAP) keymap_help(); else full = shows == PAGE;
            saver_restart();
        }
        if (shows == PAGE && h_ms() - touched >= PLANETS_AFTER) { shows = PLANETS; saver_restart(); }
        if (volume_shown && (int32_t)(h_ms() - volume_shown) >= 0) { volume_shown = 0; full = true; if (shows == MAP) keymap_help(); }
        M->draw(full && shows == PAGE);
        if (volume_shown && shows != PLANETS) draw_volume();
        if (h_ms() - second >= 1000u) {
            second = h_ms();
            if (shows == MAP && !volume_shown) draw_load();
            if (second / 1000u % 5u == 0u) {
                int worst, mean = audio_load(&worst);
                ESP_LOGI(TAG, "render %d%% of a block, worst %d%%; %u bytes free", mean, worst,
                         (unsigned)heap_caps_get_free_size(MALLOC_CAP_INTERNAL));
            }
        }
        if (shows != PLANETS) lcd_flush();
        else if (sending) sending = lcd_flush_some();
        else if (h_ms() - frame >= PLANETS_EVERY && saver_step(h_ms(), audio_level())) {   /* (draw() has the band's work to do) */
            frame = h_ms();
            sending = true;
            if (volume_shown) draw_volume();
        }
        if (audio_quiet()) store_flush();
        vTaskDelay(pdMS_TO_TICKS(2));
    }
}

void app_main(void)
{
    i2c_master_bus_handle_t bus;
    i2c_master_bus_config_t b = {.i2c_port = I2C_NUM_0, .sda_io_num = PIN_I2C_SDA, .scl_io_num = PIN_I2C_SCL,
                                 .clk_source = I2C_CLK_SRC_DEFAULT, .glitch_ignore_cnt = 7, .flags.enable_internal_pullup = true};
    gpio_config_t g0 = {.pin_bit_mask = 1ull << PIN_BTN_G0, .mode = GPIO_MODE_INPUT, .pull_up_en = GPIO_PULLUP_ENABLE};
    ESP_ERROR_CHECK(gpio_config(&g0));
    if (gfx_init()) { ESP_LOGE(TAG, "no memory for the screen"); return; }
    store_init();
    lcd_init();
    ESP_ERROR_CHECK(i2c_new_master_bus(&b, &bus));
    kbd_init(bus);
    jobs_start();
    if (M->init(&HOST)) {
        ESP_LOGE(TAG, "the module did not start");
        gfx_str(4, 60, "ORRERY DID NOT START: SEE THE CONSOLE", 0xffff);
        lcd_flush(); lcd_backlight();
        return;
    }
    if (store_volume() >= 0) volume = store_volume();
    audio_set_volume(volume);
    audio_start(bus, M);
    if (xTaskCreatePinnedToCore(ui_loop, "ui", 8192, NULL, 5, NULL, CORE_AUDIO) != pdPASS) ESP_LOGE(TAG, "no memory for the UI task");
}
