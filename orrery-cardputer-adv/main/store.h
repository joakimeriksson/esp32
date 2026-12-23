/* SPDX-License-Identifier: GPL-3.0-only */
/* The module's settings record and banks, in NVS. */
#pragma once
#include <stdint.h>
void store_init(void);
int store_load(void *p, uint32_t n);            /* hb_host_t.load / save / bank_load_n / bank_save_n */
void store_save(const void *p, uint32_t n);
int store_bank_load(uint32_t i, void *p, uint32_t n);
int store_bank_save(uint32_t i, const void *p, uint32_t n);
int store_volume(void);                         /* -1: none kept */
void store_set_volume(int v);
/* writes what waits; the flash cannot be read meanwhile, so the sound stops for it: call it when nothing sounds */
void store_flush(void);
