/* SPDX-License-Identifier: GPL-3.0-only */
/* The planets: a clockwork orrery, shown when no key has been pressed for a while. */
#pragma once
#include <stdint.h>
/* a frame over the whole screen, a short step a call, for the band's work to go on between them; 1: that was its last.
 * ms, the time, and level 0 .. 255, how loud the band is (the sun swells with it), are taken at its first */
int saver_step(uint32_t ms, int level);
void saver_restart(void);                       /* the next step is a frame's first */
