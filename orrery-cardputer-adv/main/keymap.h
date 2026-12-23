/* SPDX-License-Identifier: GPL-3.0-only */
/* The Cardputer's 4 x 14 keys as the FM-1's panel: 27 note keys, 13 buttons, 7 encoders, and the volume. */
#pragma once
#include <stdint.h>
typedef enum { K_NONE, K_NOTE, K_BTN, K_ENC, K_VOL } key_kind_t;
typedef struct { uint8_t kind, id; int8_t dir; } key_action_t;   /* id: note key 0..26, HB_BTN_*, HB_ENC_*; dir: +-1 */
extern const key_action_t KEYMAP[4][14];
/* the TCA8418's key-event byte (bit 7: down) as a place on the keyboard; 0: not a key */
int keymap_decode(uint8_t event, int *row, int *col, int *down);
void keymap_help(void);                         /* the map, drawn over the screen */
