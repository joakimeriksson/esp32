/* SPDX-License-Identifier: GPL-3.0-only */
/* What orrery-fm1's module.cfg sets for the FM-1, for the ESP32-S3; included before every file of ORRERY's.
 *
 * MD_SINGLE_CORE holds here too: audio (render) and the UI (all else) are two tasks pinned to core 1, audio the higher,
 * and render never blocks, so audio preempts the UI and never the reverse, as the FM-1's interrupt does. The other core
 * only runs jobs handed over by host.c, with barriers of its own. */
#pragma once
#define MD_SINGLE_CORE
#ifdef ESP_PLATFORM
#define MD_HOT_SECTION ".iram1.md"              /* the renders' loops in internal RAM, out of the flash cache's way */
#define ARP_HOT __attribute__((section(".iram1.arp")))
#define EM_HOT __attribute__((section(".iram1.em")))
#define MP_HOT __attribute__((section(".iram1.mp")))
#endif
