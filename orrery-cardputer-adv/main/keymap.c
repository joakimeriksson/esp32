/* SPDX-License-Identifier: GPL-3.0-only */
#include "hb_module.h"
#include "keymap.h"
#include "gfx.h"

#define N(k) {K_NOTE, k, 0}                     /* 0 is F3 */
#define B(b) {K_BTN, HB_BTN_##b, 0}
#define E(e, d) {K_ENC, HB_ENC_##e, d}
#define V(d) {K_VOL, 0, d}
/* The lower two rows are a piano from F3 at Z to A#4 at ', each black key over the gap to its right; it goes on at
 * I with B4, up to G5 at \. The encoders are pairs, up over down. */
const key_action_t KEYMAP[4][14] = {
/*  `        1            2            3            4            5             6                7              8       9      0      -            =      del        */
  {B(SAVE), E(KNOB1, 1), E(KNOB2, 1), E(KNOB3, 1), E(KNOB4, 1), E(SELECT, 1), E(ALGORITHM, 1), E(PRESETS, 1), B(ARP), N(20), N(22), B(OCT_DOWN), N(25), B(OCT_UP)},
/*  tab      q            w            e            r            t             y                u              i       o      p      [            ]      \          */
  {B(EDIT), E(KNOB1, -1), E(KNOB2, -1), E(KNOB3, -1), E(KNOB4, -1), E(SELECT, -1), E(ALGORITHM, -1), E(PRESETS, -1), N(18), N(19), N(21), N(23), N(24), N(26)},
/*  fn       shift    a       s     d     f     g      h     j      k     l      ;      '      enter  */
  {B(GLO), B(ENV), B(LFO), N(1), N(3), N(5), V(-1), N(8), N(10), V(1), N(13), N(15), N(17), B(SEL)},
/*  ctrl     opt     alt     z     x     c     v     b     n     m      ,      .      /      space  */
  {B(SEQ), B(FX), B(REC), N(0), N(2), N(4), N(6), N(7), N(9), N(11), N(12), N(14), N(16), B(PLAY)},
};

int keymap_decode(uint8_t event, int *row, int *col, int *down)
{
    int n = (event & 0x7f) - 1, r = n / 10, c = n % 10;   /* the chip's matrix: 7 rows by 8 columns, numbered by tens */
    if (n < 0 || r > 6 || c > 7) return 0;
    *row = c & 3;
    *col = 2 * r + (c > 3);
    *down = event >> 7;
    return 1;
}

void keymap_help(void)
{
    static const char *const LINE[] = {
        "KEYS          G0: BACK TO ORRERY",
        "",
        "1/Q KNOB1    2/W KNOB2    3/E KNOB3",
        "4/R KNOB4    5/T SELECT   6/Y ALGO",
        "7/U PRESETS (SETUP)     G/K VOL -/+",
        "",
        "TAB STRINGS  FN LEAD      SHIFT BASS",
        "A DRUMS      CTRL SEQ     OPT FX",
        "SPACE PLAY   ENTER SEL    ALT REC",
        "8 ARP        ` SAVE    - / DEL OCT-/+",
        "",
        "PIANO: Z(F3) .. /  THEN I .. \\ (G5)",
        "BLACK KEYS ON THE ROW ABOVE",
    };
    gfx_rect(0, 0, LCD_W, LCD_H, 0);
    for (unsigned i = 0; i < sizeof LINE / sizeof LINE[0]; i++)
        gfx_str(4, 3 + 10 * (int32_t)i, LINE[i], i ? HB_RGB(235, 205, 130) : HB_RGB(255, 150, 60));
}
