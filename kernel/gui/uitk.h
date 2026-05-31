#ifndef UITK_H
#define UITK_H

#include <stdint.h>
#include <stdbool.h>
#include "wm.h"

void uitk_itoa(int v, char *buf, int buflen);
void uitk_utoa(uint32_t v, char *buf, int buflen);
uint32_t uitk_prng(void);
void uitk_prng_seed(uint32_t s);

void uitk_btn(window_t *w, int x, int y, int bw, int bh, const char *label, bool hot);
bool uitk_btn_hit(int bx, int by, int bw, int bh, int mx, int my);

#endif
