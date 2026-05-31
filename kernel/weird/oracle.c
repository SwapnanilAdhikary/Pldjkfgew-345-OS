#include "oracle.h"
#include "gfx.h"
#include "wm.h"
#include "uitk.h"
#include "pit.h"
#include <stdint.h>

static window_t *oracle_w;

static const char *oracle_words[] = {
    "show","runs","sleep","invoke","plasma","star","matrix","fire",
    "mandel","sigil","storm","chamber","haiku","pldjk","holy","weird",
    "ghost","moon","wind","gate","sacred","verse","dream","light",0
};

static void oracle_draw(window_t *w) {
    uint32_t t = pit_ticks();
    gfx_fill_rect(w->x, w->y, w->w, w->h, 1);
    gfx_draw_string(w->x + 20, w->y + 16, "Oracle / GodWord", 14, 1);
    gfx_draw_string(w->x + 20, w->y + 48, "The divine intellect speaks:", 7, 1);
    int y = w->y + 80;
    for (int line = 0; line < 6; line++) {
        int n = 3 + (int)(uitk_prng() % 4);
        int x = w->x + 20;
        for (int i = 0; i < n; i++) {
            int wi = (int)(uitk_prng() % 24);
            const char *wd = oracle_words[wi];
            while (*wd && x < w->x + w->w - 40) {
                gfx_draw_char(x, y, *wd++, 11, 1);
                x += 8 * GFX_SCALE;
            }
            x += 12;
        }
        y += 14 * GFX_SCALE;
    }
    (void)t;
}
static void oracle_click(window_t *w, int mx, int my) {
    (void)w; (void)mx; (void)my;
    uitk_prng_seed(pit_ticks());
}
void app_oracle_open(void) {
    if (!oracle_w) oracle_w = wm_create(70, 60, 440, 340, "Oracle", oracle_draw, 0, oracle_click);
    else wm_focus(oracle_w);
}
void app_oracle_on_window_closed(window_t *w) {
    if (w == oracle_w) oracle_w = 0;
}
