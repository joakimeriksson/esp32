/* SPDX-License-Identifier: GPL-3.0-only */
/* The sound: 256-frame blocks at 44.1 kHz from the module, as mono (the ES8311 has one DAC) over I2S.
 *
 * The FM-1's arrangement, which the module is written for, kept: render() runs on the core of everything else and is
 * never interrupted by it, and lends the other core one job at a time. So job_wait() spins: were it to sleep, the UI
 * would run in the middle of a block. */
#include <stdatomic.h>
#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/i2s_std.h"
#include "esp_cpu.h"
#include "esp_log.h"
#include "board.h"
#include "audio.h"

#define FS 44100
#define FRAMES 256
#define BLOCK_CYCLES ((uint32_t)((uint64_t)CONFIG_ESP_DEFAULT_CPU_FREQ_MHZ * 1000000 * FRAMES / FS))
static const char *TAG = "audio";

/* ---- the other core */
static TaskHandle_t job_task;
static void (*job_fn)(uint32_t);
static uint32_t job_arg;
static atomic_bool job_out;                     /* release / acquire: what either core wrote is seen by the other */

static void job_loop(void *unused)
{
    for (;;) {
        ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
        if (!atomic_load_explicit(&job_out, memory_order_acquire)) continue;
        job_fn(job_arg);
        atomic_store_explicit(&job_out, false, memory_order_release);
    }
}
void jobs_start(void)
{
    if (xTaskCreatePinnedToCore(job_loop, "jobs", 4096, NULL, 20, &job_task, CORE_JOBS) != pdPASS) job_task = NULL;
}
int job_run(void (*fn)(uint32_t), uint32_t arg)
{
    if (!job_task || atomic_load_explicit(&job_out, memory_order_acquire)) return 0;
    job_fn = fn; job_arg = arg;
    atomic_store_explicit(&job_out, true, memory_order_release);
    xTaskNotifyGive(job_task);
    return 1;
}
int job_wait(void)
{
    while (atomic_load_explicit(&job_out, memory_order_acquire)) { }
    return 0;
}

/* ---- the codec, as M5Unified sets the Cardputer ADV's */
static void codec_init(i2c_master_bus_handle_t bus)
{
    static const uint8_t REG[][2] = {
        {0x00, 0x80},                           /* on, a slave */
        {0x01, 0xb5}, {0x02, 0x18},             /* the master clock is BCLK (32 x fs), times 8 */
        {0x0d, 0x01}, {0x12, 0x00}, {0x13, 0x10},   /* the analog part, the DAC and its output driver on */
        {0x32, 0xbf}, {0x37, 0x08},             /* 0 dB, no equalizer */
    };
    i2c_device_config_t c = {.dev_addr_length = I2C_ADDR_BIT_LEN_7, .device_address = ADDR_ES8311, .scl_speed_hz = 400000};
    i2c_master_dev_handle_t dev;
    ESP_ERROR_CHECK(i2c_master_bus_add_device(bus, &c, &dev));
    for (unsigned i = 0; i < sizeof REG / sizeof REG[0]; i++)
        if (i2c_master_transmit(dev, REG[i], 2, 20) != ESP_OK) { ESP_LOGE(TAG, "the ES8311 does not answer"); return; }
}

/* ---- the blocks */
static i2s_chan_handle_t tx;
static const hb_module_t *mod;
static atomic_int gain;                         /* Q12 */
static atomic_uint quiet_blocks;
static atomic_int load_mean, load_worst, level;

void audio_set_volume(int v)
{
    /* 4096 x 10^((12 - 1.5 (20 - v)) / 20), 0 dB at 12; 0 is silence. Up to +12 dB: one voice peaks at -13 dBFS, too
     * little for the small speaker, and soft() takes what the whole band has too much */
    static const uint16_t G[VOLUME_MAX + 1] = {
        0, 613, 728, 866, 1029, 1223, 1453, 1727, 2053, 2440, 2900, 3446, 4096, 4868, 5786, 6876, 8173, 9713, 11544, 13720, 16306};
    atomic_store(&gain, G[v < 0 ? 0 : v > VOLUME_MAX ? VOLUME_MAX : v]);
}
bool audio_quiet(void) { return atomic_load(&quiet_blocks) > FS / FRAMES / 2; }
int audio_level(void) { int v = atomic_load(&level) >> 7; return v > 255 ? 255 : v; }
int audio_load(int *worst) { *worst = atomic_load(&load_worst); return atomic_load(&load_mean); }

/* straight to KNEE, then bent towards full scale, which it never passes */
#define KNEE 22000
static inline int16_t soft(int32_t v)
{
    const int32_t room = 32767 - KNEE;
    int32_t a = v < 0 ? -v : v;
    if (a <= KNEE) return (int16_t)v;
    a = KNEE + (int32_t)((int64_t)room * (a - KNEE) / (a - KNEE + room));
    return (int16_t)(v < 0 ? -a : a);
}

static void audio_loop(void *unused)
{
    static int32_t mix[2 * FRAMES];
    static int16_t pcm[2 * FRAMES];
    uint64_t sum = 0;
    uint32_t worst = 0, n = 0, late = 0;
    for (;;) {
        memset(mix, 0, sizeof mix);
        uint32_t t0 = esp_cpu_get_cycle_count();
        mod->render(mix, FRAMES);
        uint32_t dt = esp_cpu_get_cycle_count() - t0;
        int32_t g = atomic_load(&gain), peak = 0;
        for (int i = 0; i < FRAMES; i++) {
            int32_t v = (int32_t)(((int64_t)mix[2 * i] + mix[2 * i + 1]) / 2 * g >> 12);
            pcm[2 * i] = pcm[2 * i + 1] = soft(v);
            int32_t a = mix[2 * i] < 0 ? -mix[2 * i] : mix[2 * i];
            if (a > peak) peak = a;
        }
        atomic_store(&level, peak);
        if (peak < 16) atomic_fetch_add(&quiet_blocks, 1); else atomic_store(&quiet_blocks, 0);
        size_t done;
        ESP_ERROR_CHECK(i2s_channel_write(tx, pcm, sizeof pcm, &done, portMAX_DELAY));
        /* over the budget the write never waits, and the UI on this core would stop with it: leave it a tick */
        late = dt > BLOCK_CYCLES ? late + 1 : 0;
        if (late > 32) { vTaskDelay(1); late = 0; }
        sum += dt; if (dt > worst) worst = dt;
        if (++n == FS / FRAMES) {
            atomic_store(&load_mean, (int)(sum / n * 100 / BLOCK_CYCLES));
            atomic_store(&load_worst, (int)((uint64_t)worst * 100 / BLOCK_CYCLES));
            sum = 0; worst = n = 0;
        }
    }
}

void audio_start(i2c_master_bus_handle_t bus, const hb_module_t *m)
{
    mod = m;
    i2s_chan_config_t c = I2S_CHANNEL_DEFAULT_CONFIG(I2S_NUM_0, I2S_ROLE_MASTER);
    c.dma_desc_num = 3;                         /* 17 ms at the most between a key and its sound */
    c.dma_frame_num = FRAMES;
    c.auto_clear_after_cb = true;               /* silence, not the last block again, while the flash is written */
    ESP_ERROR_CHECK(i2s_new_channel(&c, &tx, NULL));
    i2s_std_config_t s = {
        .clk_cfg = I2S_STD_CLK_DEFAULT_CONFIG(FS),
        .slot_cfg = I2S_STD_PHILIPS_SLOT_DEFAULT_CONFIG(I2S_DATA_BIT_WIDTH_16BIT, I2S_SLOT_MODE_STEREO),
        .gpio_cfg = {.mclk = I2S_GPIO_UNUSED, .bclk = PIN_I2S_BCLK, .ws = PIN_I2S_WS, .dout = PIN_I2S_DOUT, .din = I2S_GPIO_UNUSED},
    };
    ESP_ERROR_CHECK(i2s_channel_init_std_mode(tx, &s));
    codec_init(bus);
    ESP_ERROR_CHECK(i2s_channel_enable(tx));
    if (xTaskCreatePinnedToCore(audio_loop, "audio", 6144, NULL, 20, NULL, CORE_AUDIO) != pdPASS) ESP_LOGE(TAG, "no memory for the audio task");
}
