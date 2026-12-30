/* SPDX-License-Identifier: GPL-3.0-only */
#pragma once
#include <stdbool.h>
#include <stdint.h>
#include "driver/i2c_master.h"
#include "hb_module.h"
#define VOLUME_MAX 20
/* the second core for render(): hb_host_t.c1_run / c1_wait. jobs_start before the module's init */
void jobs_start(void);
int job_run(void (*fn)(uint32_t), uint32_t arg);
int job_wait(void);
void audio_start(i2c_master_bus_handle_t bus, const hb_module_t *m);
void audio_set_volume(int v);                   /* 0 .. VOLUME_MAX, 1.5 dB a step */
bool audio_quiet(void);                         /* nothing has sounded for half a second */
int audio_level(void);                          /* the last block's peak, 0 .. 255, whatever the volume is */
int audio_load(int *worst);                     /* render's share of a block's time in percent, the last second: mean, worst */
