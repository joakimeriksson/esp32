/* SPDX-License-Identifier: GPL-3.0-only */
/* The real module and the Cardputer's own gfx.c and keymap.c on the computer, keys pressed by their names: draws each
 * page to test/out/NAME.ppm, and checks the keyboard. Built and run by test/run.sh. */
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "hb_module.h"
#include "../main/gfx.h"
#include "../main/keymap.h"
#include "../main/saver.h"

extern const hb_module_t orrery_module;
static uint64_t frames;
static uint32_t last_text_y;
static uint32_t h_ms(void) { return (uint32_t)(frames * 1000 / 44100); }
static uint32_t h_ticks(void) { return (uint32_t)frames; }
static void h_log(const char *s) { fprintf(stderr, "log: %s\n", s); }
static void h_log_u32(const char *s, uint32_t v) { fprintf(stderr, "log: %s %x\n", s, v); }
static void h_led(uint32_t a, uint32_t b) { (void)a; (void)b; }
static void h_base(uint32_t n) { (void)n; }
static uint32_t h_rand(void) { static uint32_t r = 1; return r = r * 1664525u + 1013904223u; }
static uint8_t bank[3][8176], rec[240]; static int bank_n[3] = {-1, -1, -1}; static uint32_t rec_n;
static int h_load(void *p, uint32_t n) { if (n != rec_n) return 1; memcpy(p, rec, n); return 0; }
static void h_save(const void *p, uint32_t n) { memcpy(rec, p, n); rec_n = n; }
static int h_bl(uint32_t i, void *p, uint32_t n) { if (bank_n[i] < 0 || bank_n[i] > (int)n) return -1; memcpy(p, bank[i], (size_t)bank_n[i]); return bank_n[i]; }
static int h_bs(uint32_t i, const void *p, uint32_t n) { memcpy(bank[i], p, n); return bank_n[i] = (int)n; }
/* a second core that is this one: the module's split path runs, in order */
static int h_run(void (*fn)(uint32_t), uint32_t a) { fn(a); return 1; }
static int h_wait(void) { return 0; }
static void h_text(int32_t x, int32_t y, int32_t w, uint32_t big, const char *s, uint16_t fg, uint32_t c)
{
    (void)last_text_y;
    if ((int)strlen(s) * 6 - 1 > w) printf("too wide (%d px): \"%s\"\n", (int)w, s);
    gfx_fm1_text(x, y, w, big, s, fg, c);
}
static const hb_host_t HOST = {.abi = HB_ABI, .size = sizeof(hb_host_t), .ms = h_ms, .ticks = h_ticks, .log = h_log, .log_u32 = h_log_u32,
    .fill = gfx_fm1_fill, .text = h_text, .led = h_led, .rand = h_rand, .load = h_load, .save = h_save, .bank_load_n = h_bl,
    .bank_save_n = h_bs, .c1_run = h_run, .c1_wait = h_wait, .key_base = h_base};

static int32_t peak;
static void run(uint32_t ms)
{
    static int32_t mix[512];
    for (uint64_t end = frames + ms * 44100ull / 1000; frames < end; frames += 256) {
        memset(mix, 0, sizeof mix);
        orrery_module.render(mix, 256);
        for (int i = 0; i < 512; i++) { int32_t a = abs(mix[i]); if (a > peak) peak = a; }
        orrery_module.draw(0);
    }
}
static const char *const NAME[4][14] = {
    {"`", "1", "2", "3", "4", "5", "6", "7", "8", "9", "0", "-", "=", "del"},
    {"tab", "q", "w", "e", "r", "t", "y", "u", "i", "o", "p", "[", "]", "\\"},
    {"fn", "shift", "a", "s", "d", "f", "g", "h", "j", "k", "l", ";", "'", "enter"},
    {"ctrl", "opt", "alt", "z", "x", "c", "v", "b", "n", "m", ",", ".", "/", "space"}};
static void press(const char *name, int down)
{
    for (int r = 0; r < 4; r++) for (int c = 0; c < 14; c++) if (!strcmp(NAME[r][c], name)) {
        int rr, cc, d;                          /* through the chip's event byte, as on the board */
        assert(keymap_decode((uint8_t)((c / 2 * 10 + (c & 1) * 4 + r + 1) | down << 7), &rr, &cc, &d) && rr == r && cc == c && d == down);
        key_action_t a = KEYMAP[rr][cc];
        if (a.kind == K_NOTE) orrery_module.ui((d ? HB_EV_KEY_DOWN : HB_EV_KEY_UP) | a.id, 0);
        else if (a.kind == K_BTN) orrery_module.ui((d ? HB_EV_BTN_DOWN : HB_EV_BTN_UP) | a.id, 0);
        else if (a.kind == K_ENC && d) orrery_module.ui(HB_EV_ENC | a.id, a.dir);
        return;
    }
    fprintf(stderr, "no key %s\n", name); exit(1);
}
static void tap(const char *k) { press(k, 1); run(20); press(k, 0); run(60); }
static void shot(const char *name)
{
    char path[64]; uint8_t row[480];
    snprintf(path, sizeof path, "test/out/%s.ppm", name);
    FILE *f = fopen(path, "wb");
    if (!f) { perror(path); exit(1); }
    fprintf(f, "P6 240 135 255\n");
    for (int y = 0; y < 135; y++) {
        gfx_row(y, row);
        for (int x = 0; x < 240; x++) {
            unsigned c = (unsigned)row[2 * x] << 8 | row[2 * x + 1];
            uint8_t p[3] = {(uint8_t)(c >> 11 << 3), (uint8_t)((c >> 5 & 63) << 2), (uint8_t)((c & 31) << 3)};
            fwrite(p, 1, 3, f);
        }
    }
    fclose(f);
}
static void check_keymap(void)
{
    int notes[27] = {0}, btn[14] = {0}, enc[7][2] = {{0}}, vol = 0, seen = 0;
    for (int r = 0; r < 4; r++) for (int c = 0; c < 14; c++) {
        key_action_t a = KEYMAP[r][c];
        if (a.kind == K_NOTE) notes[a.id]++; else if (a.kind == K_BTN) btn[a.id]++;
        else if (a.kind == K_ENC) enc[a.id][a.dir > 0]++; else if (a.kind == K_VOL) vol++;
        else assert(!"a key without a use");
    }
    for (int i = 0; i < 27; i++) assert(notes[i] == 1);
    for (int i = 0; i < 14; i++) assert(btn[i] == (i != HB_BTN_HOME));   /* HOME is the dock's, not the module's */
    for (int i = 0; i < 7; i++) assert(enc[i][0] == 1 && enc[i][1] == 1);
    assert(vol == 2);
    for (int e = 0; e < 128; e++) { int r, c, d; if (keymap_decode((uint8_t)e, &r, &c, &d)) { assert(r < 4 && c < 14); seen++; } }
    assert(seen == 56);
    printf("keymap: 27 notes, 13 buttons, 7 encoders both ways, volume; 56 keys\n");
}
int main(void)
{
    check_keymap();
    assert(!gfx_init());
    assert(!orrery_module.init(&HOST));
    orrery_module.draw(1); run(300);
    shot("01-lead");
    tap("fn"); shot("02-play");
    tap("tab"); shot("03-strings"); tap("shift"); shot("04-bass"); tap("a"); shot("05-drums");
    tap("ctrl"); shot("06-chords"); tap("ctrl"); shot("07-steps"); tap("ctrl"); shot("08-song");
    tap("opt"); shot("09-mix"); tap("opt"); shot("10-parts"); tap("opt"); shot("11-fxseq"); tap("opt"); shot("12-echo");
    tap("fn"); run(500);
    assert(peak < 64); printf("silent before a key: peak %d\n", (int)peak);
    peak = 0; press("z", 1); run(400); press("z", 0); assert(peak > 300); printf("a key sounds: peak %d\n", (int)peak);
    run(3000); tap("space"); peak = 0; run(4000); assert(peak > 1000); printf("the band plays: peak %d\n", (int)peak);
    tap("q"); shot("13-playing");
    tap("space"); for (int i = 0; i < 6; i++) tap("7");
    shot("14-setup-banner"); run(2500);
    tap("ctrl"); shot("15-backing-chords"); tap("ctrl"); shot("16-backing-bass"); tap("ctrl"); shot("17-backing-sections");
    tap("`"); assert(bank_n[1] > 0 && bank_n[2] > 0 && rec_n == 240); printf("SAVE keeps the record and both banks\n");
    keymap_help(); shot("18-help");
    for (uint32_t t = 0; t < 120000u; t += 250u) while (!saver_step(t, (int)(t / 250u % 256u))) { }
    while (!saver_step(23000, 255)) { } shot("19-planets");
    for (int i = 0; i < 60; i++) while (!saver_step(61000, 0)) { }
    shot("20-planets-quiet");
    orrery_module.draw(1); shot("21-page-again");
    return 0;
}
