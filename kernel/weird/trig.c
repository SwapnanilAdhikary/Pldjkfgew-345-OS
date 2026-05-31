#include "trig.h"

int trig_sin(int a) {
    a &= 63;
    if (a < 16) return (int)(a * 8);
    if (a < 32) return (int)((32 - a) * 8);
    if (a < 48) return (int)((a - 32) * -8);
    return (int)((64 - a) * -8);
}

int trig_cos(int a) { return trig_sin(a + 16); }
