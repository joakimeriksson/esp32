/* SPDX-License-Identifier: GPL-3.0-only */
#include <math.h>
#include "gfx.h"
#include "hb_module.h"
#include "saver.h"

#define CX 120
#define CY 67
#define TILT 0.50f                              /* the rings seen from above at a slant: their height over their width */
#define TURN 6.2831853f

typedef struct { uint8_t orbit, r, ring, moon; float period, start; uint8_t lit[3], dark[3]; } planet_t;
static const planet_t P[] = {                   /* seconds a turn: far apart and never in step, as the real ones */
    { 25, 2, 0, 0,   7.3f, 0.10f, {200, 180, 160}, { 80,  70,  60}},
    { 40, 4, 0, 0,  12.7f, 0.55f, {255, 205, 120}, {120,  80,  40}},
    { 56, 4, 0, 1,  19.9f, 0.30f, { 90, 170, 255}, { 25,  60, 130}},
    { 72, 3, 0, 0,  31.0f, 0.80f, {255, 110,  70}, {120,  40,  25}},
    { 91, 8, 0, 1,  53.0f, 0.05f, {240, 190, 140}, {120,  80,  50}},
    {111, 6, 1, 0,  83.0f, 0.42f, {235, 215, 150}, {115, 100,  60}},
};
#define N (int)(sizeof P / sizeof P[0])

static uint16_t rgb(const uint8_t c[3]) { return HB_RGB(c[0], c[1], c[2]); }

/* a ball, its lit side towards (lx, ly) */
static void ball(int cx, int cy, int r, int lx, int ly, uint16_t lit, uint16_t dark)
{
    for (int y = -r; y <= r; y++)
        for (int x = -r; x <= r; x++)
            if (x * x + y * y <= r * r + r / 2) gfx_dot(cx + x, cy + y, x * lx + y * ly >= 0 ? lit : dark);
}
static void ellipse(int cx, int cy, float a, float b, float from, float to, uint16_t c)
{
    int n = (int)(a * TURN * (to - from)) + 4;
    for (int i = 0; i <= n; i++) {
        float t = (from + (to - from) * (float)i / (float)n) * TURN;
        gfx_dot(cx + (int)lroundf(a * cosf(t)), cy + (int)lroundf(b * sinf(t)), c);
    }
}
static void line(int x0, int y0, int x1, int y1, uint16_t c)
{
    int dx = x1 - x0, dy = y1 - y0, n = (dx < 0 ? -dx : dx) > (dy < 0 ? -dy : dy) ? (dx < 0 ? -dx : dx) : (dy < 0 ? -dy : dy);
    for (int i = 0; i <= n; i++) gfx_dot(x0 + (n ? dx * i / n : 0), y0 + (n ? dy * i / n : 0), c);
}
static void stars(uint32_t ms)
{
    uint32_t s = 0x4f52u;
    for (int i = 0; i < 70; i++) {
        s = s * 1664525u + 1013904223u;
        int x = (int)(s >> 8) % LCD_W, y = (int)(s >> 20) % LCD_H;
        uint32_t t = (ms / 160u + (s >> 4)) % 64u;   /* now and then one twinkles */
        gfx_dot(x, y, t < 3u ? HB_RGB(230, 230, 255) : i % 4 ? HB_RGB(60, 60, 85) : HB_RGB(120, 120, 150));
    }
}
static void planet(const planet_t *p, float t, int x, int y)
{
    int lx = CX - x, ly = CY - y;
    uint16_t halo = HB_RGB(190, 160, 100);
    float m = t * TURN / 3.1f;
    int mx = x + (int)lroundf((p->r + 5) * cosf(m)), my = y + (int)lroundf((p->r + 5) * TILT * sinf(m));
    if (p->moon && sinf(m) < 0) gfx_dot(mx, my, HB_RGB(210, 210, 210));
    if (p->ring) ellipse(x, y, p->r + 5, 3, 0.5f, 1.0f, halo);   /* behind it, then before it */
    ball(x, y, p->r, lx, ly, rgb(p->lit), rgb(p->dark));
    if (p->ring) ellipse(x, y, p->r + 5, 3, 0.0f, 0.5f, halo);
    if (p->moon && sinf(m) >= 0) gfx_dot(mx, my, HB_RGB(210, 210, 210));
}

/* the rings do not move: their dots are worked out once */
static struct { uint8_t x, y; } dot[2600];
static unsigned n_dot, ring_end[N];
static void rings_init(void)
{
    for (int i = 0; i < N; i++) {
        int n = (int)(P[i].orbit * TURN);
        for (int k = 0; k < n && n_dot < sizeof dot / sizeof dot[0]; k++, n_dot++) {
            float a = (float)k / (float)n * TURN;
            dot[n_dot].x = (uint8_t)(CX + lroundf(P[i].orbit * cosf(a)));
            dot[n_dot].y = (uint8_t)(CY + lroundf(P[i].orbit * TILT * sinf(a)));
        }
        ring_end[i] = n_dot;
    }
}

static int step;
void saver_restart(void) { step = 0; }
int saver_step(uint32_t ms, int level)
{
    static float swell, t;                      /* swell: up at once, down slowly */
    static int x[N], y[N];
    if (step == 0) {
        if (!n_dot) rings_init();
        t = (float)(ms % 86400000u) / 1000.0f;
        swell = level > swell ? level : swell + (level - swell) * 0.15f;
        gfx_rect(0, 0, LCD_W, LCD_H, 0);
        stars(ms);
        for (int i = 0; i < N; i++) {
            float a = (t / P[i].period + P[i].start) * TURN;
            x[i] = CX + (int)lroundf(P[i].orbit * cosf(a));
            y[i] = CY + (int)lroundf(P[i].orbit * TILT * sinf(a));
        }
    } else if (step <= N) {
        for (unsigned k = step > 1 ? ring_end[step - 2] : 0; k < ring_end[step - 1]; k++) gfx_dot(dot[k].x, dot[k].y, HB_RGB(75, 60, 35));
    } else if (step == N + 1) {
        for (int i = 0; i < N; i++) line(CX, CY, x[i], y[i], HB_RGB(130, 100, 50));   /* the brass arms */
        for (int i = 0; i < N; i++) if (y[i] < CY) planet(&P[i], t, x[i], y[i]);
    } else {
        int r = 7 + (int)(swell * 5.0f / 255.0f);
        ball(CX, CY, r + 2, 0, 0, HB_RGB(120, 60, 10), 0);
        ball(CX, CY, r, 0, 0, HB_RGB(255, 170, 40), 0);
        ball(CX, CY, r - 3, 0, 0, HB_RGB(255, 225, 130), 0);
        for (int i = 0; i < N; i++) if (y[i] >= CY) planet(&P[i], t, x[i], y[i]);
        step = 0;
        return 1;
    }
    step++;
    return 0;
}
