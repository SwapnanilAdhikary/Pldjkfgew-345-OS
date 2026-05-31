#include "uitk.h"
#include "gfx.h"
#include "pit.h"

static uint32_t prng_state = 1;

void uitk_prng_seed(uint32_t s) { prng_state = s ? s : 1; }
uint32_t uitk_prng(void) {
    prng_state = prng_state * 1103515245u + 12345u;
    return prng_state;
}

void uitk_itoa(int v, char *buf, int buflen) {
    if (!buf || buflen < 2) return;
    int i = 0;
    bool neg = v < 0;
    if (neg) v = -v;
    if (v == 0) { buf[0] = '0'; buf[1] = 0; return; }
    char tmp[16];
    while (v && i < 15) { tmp[i++] = (char)('0' + (v % 10)); v /= 10; }
    int o = 0;
    if (neg && o < buflen - 1) buf[o++] = '-';
    while (i && o < buflen - 1) buf[o++] = tmp[--i];
    buf[o] = 0;
}

void uitk_utoa(uint32_t v, char *buf, int buflen) {
    uitk_itoa((int)v, buf, buflen);
}

void uitk_btn(window_t *w, int x, int y, int bw, int bh, const char *label, bool hot) {
    (void)w;
    gfx_fill_rect(x, y, bw, bh, hot ? 11 : 9);
    gfx_draw_rect(x, y, bw, bh, 15);
    gfx_draw_string(x + 6, y + 4, label, 15, hot ? 11 : 9);
}

bool uitk_btn_hit(int bx, int by, int bw, int bh, int mx, int my) {
    return mx >= bx && mx < bx + bw && my >= by && my < by + bh;
}
