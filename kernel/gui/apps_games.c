#include "apps.h"
#include "gfx.h"
#include "wm.h"
#include "uitk.h"
#include "pit.h"
#include "mouse.h"
#include "desktop.h"
#include "weird/trig.h"
#include "weird/music_log.h"
#include <stdint.h>
#include <stdbool.h>

static window_t *ball_w, *donut_w, *dvd_w, *life_w, *tarot_w;
static window_t *glyph_w, *conf_w, *scope_w, *bells_w;

/* Magic 8-ball */
static const char *ball_ans[] = {
    "Yes","No","Maybe","Ask later","Sure","Doubt","Signs point yes","Never"
};
static int ball_idx = -1;
static void ball_draw(window_t *w) {
    gfx_fill_rect(w->x, w->y, w->w, w->h, 1);
    gfx_fill_rect(w->x + w->w/2 - 60, w->y + 40, 120, 120, 9);
    gfx_draw_string(w->x + 40, w->y + 16, "Magic 8-Ball", 14, 1);
    if (ball_idx >= 0)
        gfx_draw_string(w->x + 50, w->y + 90, ball_ans[ball_idx & 7], 15, 9);
    else
        gfx_draw_string(w->x + 50, w->y + 90, "Click me", 7, 9);
}
static void ball_click(window_t *w, int mx, int my) {
    (void)w; (void)mx; (void)my;
    ball_idx = (int)(uitk_prng() & 7);
}
void app_eightball_open(void) {
    if (!ball_w) ball_w = wm_create(90, 70, 300, 220, "8-Ball", ball_draw, 0, ball_click);
    else wm_focus(ball_w);
}

/* Donut */
static void donut_draw(window_t *w) {
    int t = (int)(pit_ticks() & 255);
    gfx_fill_rect(w->x, w->y, w->w, w->h, 1);
    int cx = w->x + w->w/2, cy = w->y + w->h/2;
    for (int j = 0; j < 24; j++) {
        int a2 = (j * 11 + t) & 63;
        for (int i = 0; i < 40; i++) {
            int a1 = (i * 4 + t) & 63;
            int px = cx + (trig_cos(a1) * 40 + trig_cos(a2) * 16) / 256;
            int py = cy + (trig_sin(a1) * 20 + trig_sin(a2) * 40) / 256;
            gfx_put_pixel(px, py, (uint8_t)(2 + (i & 3)));
        }
    }
    gfx_draw_string(w->x + 20, w->y + 12, "Holy Donut", 14, 1);
}
void app_donut_open(void) {
    if (!donut_w) donut_w = wm_create(110, 80, 360, 320, "Donut", donut_draw, 0, 0);
    else wm_focus(donut_w);
}

/* DVD logo */
static int dvd_x = 40, dvd_y = 40, dvd_dx = 2, dvd_dy = 2;
static uint8_t dvd_c = 12;
static void dvd_draw(window_t *w) {
    dvd_x += dvd_dx; dvd_y += dvd_dy;
    if (dvd_x <= 0 || dvd_x >= w->w - 48) { dvd_dx = -dvd_dx; dvd_c = (uint8_t)(uitk_prng() & 15); }
    if (dvd_y <= 0 || dvd_y >= w->h - 24) { dvd_dy = -dvd_dy; dvd_c = (uint8_t)(uitk_prng() & 15); }
    if (dvd_x <= 4 && dvd_y <= 4) gfx_fill_rect(w->x, w->y, w->w, w->h, 15);
    else gfx_fill_rect(w->x, w->y, w->w, w->h, 1);
    gfx_fill_rect(w->x + dvd_x, w->y + dvd_y, 48, 24, dvd_c);
    gfx_draw_string(w->x + dvd_x + 8, w->y + dvd_y + 6, "DVD", 15, dvd_c);
}
void app_dvd_open(void) {
    if (!dvd_w) dvd_w = wm_create(130, 90, 400, 300, "DVD", dvd_draw, 0, 0);
    else wm_focus(dvd_w);
}

/* Life */
#define LW 64
#define LH 48
static uint8_t life_a[LW * LH], life_b[LW * LH];
static bool life_use_a = true;
static bool life_run = false;

static uint8_t *life_cur(void) { return life_use_a ? life_a : life_b; }
static uint8_t *life_nxt(void) { return life_use_a ? life_b : life_a; }
static int life_at(int x, int y) {
    if (x < 0 || y < 0 || x >= LW || y >= LH) return 0;
    return life_cur()[y * LW + x];
}
static void life_step(void) {
    for (int y = 0; y < LH; y++)
        for (int x = 0; x < LW; x++) {
            int n = 0;
            for (int dy = -1; dy <= 1; dy++)
                for (int dx = -1; dx <= 1; dx++)
                    if (dx || dy) n += life_at(x + dx, y + dy);
            int v = life_at(x, y);
            life_nxt()[y * LW + x] = (uint8_t)((n == 3 || (n == 2 && v)) ? 1 : 0);
        }
    life_use_a = !life_use_a;
}
static void life_draw(window_t *w) {
    if (life_run && (pit_ticks() & 7) == 0) life_step();
    int cs = 6;
    gfx_fill_rect(w->x, w->y, w->w, w->h, 1);
    for (int y = 0; y < LH; y++)
        for (int x = 0; x < LW; x++)
            if (life_cur()[y * LW + x])
                gfx_fill_rect(w->x + 8 + x*cs, w->y + 8 + y*cs, cs-1, cs-1, 10);
    gfx_draw_string(w->x + 8, w->y + w->h - 20, "Space step click seed", 7, 1);
}
static void life_click(window_t *w, int mx, int my) {
    int cs = 6;
    int gx = (mx - 8) / cs, gy = (my - 8) / cs;
    if (gx >= 0 && gx < LW && gy >= 0 && gy < LH) life_cur()[gy * LW + gx] = 1;
    (void)w;
}
static void life_scan(window_t *w, uint8_t sc) {
    (void)w;
    if (sc == 0x39) { life_step(); return; }
    if (sc == 0x48) life_run = false;
    if (sc == 0x50) life_run = true;
}
void app_life_open(void) {
    if (!life_w) {
        for (int i = 0; i < LW * LH; i++) life_a[i] = life_b[i] = 0;
        life_w = wm_create(150, 100, 420, 340, "Life", life_draw, 0, life_click);
        life_w->on_scancode = life_scan;
    } else wm_focus(life_w);
}

/* Tarot */
static const char *tarot_card[] = {"Sun","Moon","Tower","Star","Lovers","Hermit","World","Death"};
static const char *tarot_mean[] = {"Joy","Dreams","Change","Hope","Union","Silence","Whole","End"};
static int tarot_i = -1;
static void tarot_draw(window_t *w) {
    gfx_fill_rect(w->x, w->y, w->w, w->h, 3);
    gfx_draw_string(w->x + 40, w->y + 20, "Sigil Tarot", 14, 3);
    if (tarot_i >= 0) {
        gfx_draw_string(w->x + 60, w->y + 80, tarot_card[tarot_i], 15, 3);
        gfx_draw_string(w->x + 40, w->y + 120, tarot_mean[tarot_i], 7, 3);
    } else gfx_draw_string(w->x + 50, w->y + 90, "Click draw", 7, 3);
}
static void tarot_click(window_t *w, int mx, int my) {
    (void)w; (void)mx; (void)my;
    tarot_i = (int)(uitk_prng() & 7);
}
void app_tarot_open(void) {
    if (!tarot_w) tarot_w = wm_create(170, 110, 320, 240, "Tarot", tarot_draw, 0, tarot_click);
    else wm_focus(tarot_w);
}

/* GlyphGen */
static void glyph_draw(window_t *w) {
    uint32_t seed = pit_ticks();
    gfx_fill_rect(w->x, w->y, w->w, w->h, 1);
    int cx = w->x + w->w/2, cy = w->y + w->h/2;
    for (int i = 0; i < 64; i++) {
        int a = (int)((seed + i * 17) & 255);
        int r = 30 + (int)(uitk_prng() % 80);
        int px = cx + (trig_sin(a) * r) / 256;
        int py = cy + (trig_cos(a) * r) / 256;
        gfx_draw_line(cx, cy, px, py, (uint8_t)(2 + (i & 7)));
    }
    gfx_draw_string(w->x + 20, w->y + 12, "Glyph Generator", 11, 1);
}
void app_glyph_open(void) {
    if (!glyph_w) glyph_w = wm_create(190, 120, 360, 320, "GlyphGen", glyph_draw, 0, 0);
    else wm_focus(glyph_w);
}

/* Confess */
static const char *confess_bot[] = {
    "Tell me more.","Why do you feel that?","God sees.","The system listens.",
    "Have you sinned?","Speak in haiku.","Interesting.","Go on."
};
static char confess_log[512];
static int confess_len;
static char confess_line[64];
static int confess_line_len;

static void confess_draw(window_t *w) {
    gfx_fill_rect(w->x, w->y, w->w, w->h, 7);
    gfx_draw_string(w->x + 12, w->y + 8, "Confession Booth", 4, 7);
    int y = w->y + 28, col = 0;
    for (int i = 0; i < confess_len && y < w->y + w->h - 24; i++) {
        if (confess_log[i] == '\n') { y += 12; col = 0; continue; }
        gfx_draw_char(w->x + 12 + col * 8, y, confess_log[i], 0, 7);
        col++;
        if (col > 48) { col = 0; y += 12; }
    }
    gfx_draw_string(w->x + 12, w->y + w->h - 20, confess_line, 8, 7);
}
static void confess_add(const char *s) {
    while (*s && confess_len < (int)sizeof(confess_log) - 2)
        confess_log[confess_len++] = *s++;
    confess_log[confess_len] = 0;
}
static void confess_key(window_t *w, char c) {
    (void)w;
    if (c == '\n') {
        confess_add("You: "); confess_add(confess_line); confess_add("\nBot: ");
        confess_add(confess_bot[uitk_prng() & 7]); confess_add("\n");
        confess_line_len = 0; confess_line[0] = 0;
        return;
    }
    if (c == '\b') {
        if (confess_line_len) confess_line[--confess_line_len] = 0;
        return;
    }
    if (c >= 32 && confess_line_len < 60) {
        confess_line[confess_line_len++] = c;
        confess_line[confess_line_len] = 0;
    }
}
void app_confess_open(void) {
    if (!conf_w) {
        confess_len = 0;
        confess_add("Bot: Welcome pilgrim.\n");
        conf_w = wm_create(210, 80, 400, 300, "Confess", confess_draw, confess_key, 0);
    } else wm_focus(conf_w);
}

/* Scope */
static void scope_draw(window_t *w) {
    uint32_t t = pit_ticks();
    gfx_fill_rect(w->x, w->y, w->w, w->h, 1);
    int cy = w->y + w->h/2;
    for (int x = 0; x < w->w; x += 2) {
        int a = (int)((x * 3 + t) & 255);
        int y = cy + (trig_sin(a) * (w->h/4)) / 256;
        gfx_put_pixel(w->x + x, y, 10);
        gfx_put_pixel(w->x + x, cy - (y - cy), 6);
    }
    gfx_draw_string(w->x + 16, w->y + 8, "Oscilloscope", 11, 1);
}
void app_scope_open(void) {
    if (!scope_w) scope_w = wm_create(230, 100, 420, 260, "Scope", scope_draw, 0, 0);
    else wm_focus(scope_w);
}

/* Bells */
static const uint16_t bell_div[] = {0x4CE0,0x4500,0x3E00,0x3800,0x3200,0x2D00,0x2800};
static void bells_draw(window_t *w) {
    gfx_fill_rect(w->x, w->y, w->w, w->h, 3);
    gfx_draw_string(w->x + 40, w->y + 40, "Desk Bells", 14, 3);
    gfx_draw_string(w->x + 30, w->y + 80, "Press A-G keys", 7, 3);
}
static void bells_key(window_t *w, char c) {
    (void)w;
    if (!desktop_sound_enabled()) return;
    if (c >= 'a' && c <= 'g') music_tone(bell_div[c - 'a'], 3);
    if (c >= 'A' && c <= 'G') music_tone(bell_div[c - 'A'], 3);
}
void app_bells_open(void) {
    if (!bells_w) bells_w = wm_create(250, 120, 300, 200, "Bells", bells_draw, bells_key, 0);
    else wm_focus(bells_w);
}

void app_games_on_window_closed(window_t *w) {
    if (w == ball_w) ball_w = 0;
    if (w == donut_w) donut_w = 0;
    if (w == dvd_w) dvd_w = 0;
    if (w == life_w) life_w = 0;
    if (w == tarot_w) tarot_w = 0;
    if (w == glyph_w) glyph_w = 0;
    if (w == conf_w) conf_w = 0;
    if (w == scope_w) scope_w = 0;
    if (w == bells_w) bells_w = 0;
}
