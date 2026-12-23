/* SPDX-License-Identifier: GPL-3.0-only */
#include <stdio.h>
#include <string.h>
#include "esp_log.h"
#include "nvs.h"
#include "nvs_flash.h"
#include "store.h"

static nvs_handle_t nvs;
static uint8_t rec[240];
static uint32_t rec_n;                          /* a record waits */
static int vol = -1;                            /* a volume waits */

void store_init(void)
{
    esp_err_t e = nvs_flash_init();
    if (e == ESP_ERR_NVS_NO_FREE_PAGES || e == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        e = nvs_flash_init();
    }
    ESP_ERROR_CHECK(e);
    ESP_ERROR_CHECK(nvs_open("orrery", NVS_READWRITE, &nvs));
}
static int get(const char *key, void *p, uint32_t n)   /* the length kept, if it fits; -1 */
{
    size_t len = 0;
    if (nvs_get_blob(nvs, key, NULL, &len) != ESP_OK || len > n) return -1;
    return nvs_get_blob(nvs, key, p, &len) == ESP_OK ? (int)len : -1;
}
static int put(const char *key, const void *p, uint32_t n)
{
    esp_err_t e = nvs_set_blob(nvs, key, p, n);
    if (e == ESP_OK) e = nvs_commit(nvs);
    if (e != ESP_OK) ESP_LOGE("store", "%s not saved: %s", key, esp_err_to_name(e));
    return e == ESP_OK ? (int)n : -1;
}

int store_load(void *p, uint32_t n)             /* given only at the length it was saved with */
{
    size_t len = 0;
    if (nvs_get_blob(nvs, "record", NULL, &len) != ESP_OK || len != n) return 1;
    return get("record", p, n) == (int)n ? 0 : 1;
}
void store_save(const void *p, uint32_t n)
{
    if (n > sizeof rec) return;
    memcpy(rec, p, n);
    rec_n = n;
}
static const char *bank(uint32_t i, char out[8]) { snprintf(out, 8, "bank%u", (unsigned)(i & 255)); return out; }
int store_bank_load(uint32_t i, void *p, uint32_t n) { char k[8]; return get(bank(i, k), p, n); }
int store_bank_save(uint32_t i, const void *p, uint32_t n) { char k[8]; return put(bank(i, k), p, n); }
int store_volume(void) { uint8_t v; return nvs_get_u8(nvs, "volume", &v) == ESP_OK ? v : -1; }
void store_set_volume(int v) { vol = v; }
void store_flush(void)
{
    if (rec_n) { put("record", rec, rec_n); rec_n = 0; }
    if (vol >= 0) { if (nvs_set_u8(nvs, "volume", (uint8_t)vol) == ESP_OK) nvs_commit(nvs); vol = -1; }
}
