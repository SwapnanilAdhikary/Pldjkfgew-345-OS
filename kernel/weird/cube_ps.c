#include "cube_ps.h"
#include "gfx.h"
#include "pit.h"
#include <stdint.h>

#define FP_SHIFT 8
#define FP_ONE   (1 << FP_SHIFT)

static int sin_q(int a) {
    a &= 63;
    if (a < 16) return (int)(a * 8);
    if (a < 32) return (int)((32 - a) * 8);
    if (a < 48) return (int)((a - 32) * -8);
    return (int)((64 - a) * -8);
}

static int cos_q(int a) { return sin_q(a + 16); }

static void rot_y(int *x, int *z, int a) {
    int nx = ((*x) * cos_q(a) - (*z) * sin_q(a)) >> FP_SHIFT;
    int nz = ((*x) * sin_q(a) + (*z) * cos_q(a)) >> FP_SHIFT;
    *x = nx; *z = nz;
}

static void rot_x(int *y, int *z, int a) {
    int ny = ((*y) * cos_q(a) - (*z) * sin_q(a)) >> FP_SHIFT;
    int nz = ((*y) * sin_q(a) + (*z) * cos_q(a)) >> FP_SHIFT;
    *y = ny; *z = nz;
}

static const int edges[12][2] = {
    {0,1},{1,2},{2,3},{3,0},{4,5},{5,6},{6,7},{7,4},{0,4},{1,5},{2,6},{3,7}
};

void cube_ps_render_to(int ox, int oy, int w, int h, int process_count) {
    if (process_count < 1) process_count = 1;
    int angle = (int)(pit_ticks() & 255);
    int cx = ox + w / 2, cy = oy + h / 2;
    int scale = (w < h ? w : h) / 4;
    if (scale < 20) scale = 20;

    int vx[8], vy[8], vz[8];
    int base[8][3] = {
        {-FP_ONE,-FP_ONE,-FP_ONE},{ FP_ONE,-FP_ONE,-FP_ONE},
        { FP_ONE, FP_ONE,-FP_ONE},{-FP_ONE, FP_ONE,-FP_ONE},
        {-FP_ONE,-FP_ONE, FP_ONE},{ FP_ONE,-FP_ONE, FP_ONE},
        { FP_ONE, FP_ONE, FP_ONE},{-FP_ONE, FP_ONE, FP_ONE}
    };
    for (int i = 0; i < 8; i++) {
        vx[i] = base[i][0]; vy[i] = base[i][1]; vz[i] = base[i][2];
        rot_y(&vx[i], &vz[i], angle);
        rot_x(&vy[i], &vz[i], angle / 2);
        rot_y(&vx[i], &vz[i], angle / 3);
    }

    int sx[8], sy[8];
    for (int i = 0; i < 8; i++) {
        int z = vz[i] + (3 * FP_ONE);
        if (z < 1) z = 1;
        sx[i] = cx + (vx[i] * scale) / z;
        sy[i] = cy + (vy[i] * scale) / z;
    }

    gfx_fill_rect(ox, oy, w, h, 1);
    for (int e = 0; e < 12; e++) {
        int a = edges[e][0], b = edges[e][1];
        gfx_draw_line(sx[a], sy[a], sx[b], sy[b], 14);
    }
    for (int v = 0; v < process_count && v < 8; v++)
        gfx_fill_rect(sx[v] - 2, sy[v] - 2, 5, 5, (uint8_t)(2 + v));
}

void cube_ps_render(int process_count) {
    cube_ps_render_to(0, 0, GFX_W, GFX_HEIGHT, process_count);
}
