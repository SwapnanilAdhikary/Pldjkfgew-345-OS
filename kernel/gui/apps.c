#include "apps.h"
#include "gfx.h"
#include "pit.h"
#include "uitk.h"
#include <stdint.h>

static window_t *plasma_w, *star_w, *matrix_w, *fire_w, *mandel_w;

void app_plasma_draw(window_t *w) {
    uint32_t t = pit_ticks();
    for (int y = 0; y < w->h; y++)
        for (int x = 0; x < w->w; x++) {
            int v = (int)((x ^ y) + t + (x * y >> 3) + (int)(uitk_prng() & 3));
            gfx_put_pixel(w->x + x, w->y + y, (uint8_t)(v & 15));
        }
}

void app_starfield_draw(window_t *w) {
    uint32_t t = pit_ticks();
    gfx_fill_rect(w->x, w->y, w->w, w->h, 1);
    for (int i = 0; i < 80; i++) {
        int sx = (int)((i * 97 + t * 3) % w->w);
        int sy = (int)((i * 53 + t) % w->h);
        gfx_put_pixel(w->x + sx, w->y + sy, (uint8_t)(14 + (i & 1)));
    }
}

void app_matrix_draw(window_t *w) {
    uint32_t t = pit_ticks();
    gfx_fill_rect(w->x, w->y, w->w, w->h, 1);
    for (int col = 0; col < w->w; col += 8) {
        int len = (int)((t + col) % w->h);
        for (int row = 0; row < len; row += 6)
            gfx_draw_char(w->x + col, w->y + row, (char)('0' + ((col + row + t) & 7)), 10, 1);
    }
}

void app_fire_draw(window_t *w) {
    static uint8_t heat[640];
    int ww = w->w < 640 ? w->w : 640;
    for (int x = 0; x < ww; x++)
        heat[x] = (uint8_t)(180 + (uitk_prng() & 63));
    for (int y = w->h - 1; y >= 0; y--) {
        for (int x = 0; x < ww; x++) {
            uint8_t h = heat[x];
            gfx_put_pixel(w->x + x, w->y + y, (uint8_t)(h > 200 ? 12 : h > 150 ? 4 : 2));
            heat[x] = (uint8_t)((int)heat[x] - 4 + (uitk_prng() & 7));
        }
    }
}

void app_mandel_draw(window_t *w) {
    for (int py = 0; py < w->h; py++)
        for (int px = 0; px < w->w; px++) {
            int cr = px - w->w / 2, ci = py - w->h / 2;
            int zr = 0, zi = 0, iter = 0;
            while (iter < 16 && zr * zr + zi * zi < 64) {
                int nzr = (zr * zr - zi * zi) / 8 + cr / 4;
                int nzi = 2 * zr * zi / 8 + ci / 4;
                zr = nzr; zi = nzi;
                iter++;
            }
            gfx_put_pixel(w->x + px, w->y + py, (uint8_t)(iter * 3 + 2));
        }
}

static void noop_key(window_t *w, char c) { (void)w; (void)c; }

void app_plasma_open(void) {
    if (!plasma_w) plasma_w = wm_create(80, 60, 480, 360, "Plasma", app_plasma_draw, noop_key, 0);
}
void app_starfield_open(void) {
    if (!star_w) star_w = wm_create(100, 80, 480, 360, "Starfield", app_starfield_draw, noop_key, 0);
}
void app_matrix_open(void) {
    if (!matrix_w) matrix_w = wm_create(120, 100, 480, 360, "Matrix", app_matrix_draw, noop_key, 0);
}
void app_fire_open(void) {
    if (!fire_w) fire_w = wm_create(140, 120, 480, 360, "Fire", app_fire_draw, noop_key, 0);
}
void app_mandel_open(void) {
    if (!mandel_w) mandel_w = wm_create(160, 140, 480, 360, "Mandel", app_mandel_draw, noop_key, 0);
}
void app_sigilstorm_open(void) { app_plasma_open(); }

void app_on_window_closed(window_t *w) {
    if (w == plasma_w) plasma_w = 0;
    if (w == star_w) star_w = 0;
    if (w == matrix_w) matrix_w = 0;
    if (w == fire_w) fire_w = 0;
    if (w == mandel_w) mandel_w = 0;
}
