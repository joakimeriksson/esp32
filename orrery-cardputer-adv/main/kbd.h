/* SPDX-License-Identifier: GPL-3.0-only */
#pragma once
#include "driver/i2c_master.h"
void kbd_init(i2c_master_bus_handle_t bus);
int kbd_event(int *row, int *col, int *down);   /* the next key event; 0 none */
