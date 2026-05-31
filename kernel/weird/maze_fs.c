#include "maze_fs.h"
#include "gfx.h"
#include "sigilfs.h"
#include "pit.h"
#include <stdint.h>
#include <stdbool.h>

#define MW 31
#define MH 19

static uint8_t walls[MW][MH];
static int px = 1, py = 1;
static bool maze_built;
static int view_ox, view_oy, view_w, view_h;
static int cell_px = 8;

static int rng(void) {
    static uint32_t s = 0xDEADBEEF;
    s = s * 1103515245u + 12345u;
    return (int)((s >> 16) & 0x7FFF);
}

static void carve(int x, int y) {
    static const int dx[] = {0, 2, 0, -2};
    static const int dy[] = {-2, 0, 2, 0};
    int order[4] = {0, 1, 2, 3};
    for (int i = 3; i > 0; i--) {
        int j = rng() % (i + 1);
        int t = order[i]; order[i] = order[j]; order[j] = t;
    }
    walls[x][y] = 0;
    for (int i = 0; i < 4; i++) {
        int nx = x + dx[order[i]], ny = y + dy[order[i]];
        if (nx > 0 && nx < MW - 1 && ny > 0 && ny < MH - 1 && walls[nx][ny] == 1) {
            walls[x + dx[order[i]] / 2][y + dy[order[i]] / 2] = 0;
            carve(nx, ny);
        }
    }
}

void maze_fs_reset(void) {
    for (int y = 0; y < MH; y++)
        for (int x = 0; x < MW; x++)
            walls[x][y] = 1;
    carve(1, 1);
    px = py = 1;
    maze_built = true;
}

void maze_fs_set_viewport(int ox, int oy, int w, int h) {
    view_ox = ox; view_oy = oy; view_w = w; view_h = h;
    cell_px = w / MW;
    if (cell_px < 4) cell_px = 4;
    if (cell_px > 10) cell_px = 10;
}

void maze_fs_render(void) {
    if (!maze_built) maze_fs_reset();
    gfx_fill_rect(view_ox, view_oy, view_w, view_h, 1);
    uint32_t n = sigilfs_chamber_count();
    for (int y = 0; y < MH; y++) {
        for (int x = 0; x < MW; x++) {
            int sx = view_ox + x * cell_px;
            int sy = view_oy + y * cell_px;
            if (walls[x][y])
                gfx_fill_rect(sx, sy, cell_px, cell_px, 9);
            else
                gfx_fill_rect(sx, sy, cell_px, cell_px, 1);
            if (!walls[x][y] && n > 0) {
                uint32_t idx = (uint32_t)((x + y * MW) % (int)n);
                if ((pit_ticks() + idx) % 40 < 5)
                    gfx_fill_rect(sx + 1, sy + 1, cell_px - 2, cell_px - 2, 13);
            }
        }
    }
    int sx = view_ox + px * cell_px + cell_px / 2 - 2;
    int sy = view_oy + py * cell_px + cell_px / 2 - 2;
    gfx_fill_rect(sx, sy, 5, 5, 14);
}

void maze_fs_move(int dx, int dy) {
    if (!maze_built) maze_fs_reset();
    int nx = px + dx, ny = py + dy;
    if (nx < 0 || ny < 0 || nx >= MW || ny >= MH) return;
    if (walls[nx][ny]) return;
    px = nx;
    py = ny;
    maze_fs_render();
}

void maze_fs_click_at(int mx, int my) {
    int cx = (mx - view_ox) / cell_px;
    int cy = (my - view_oy) / cell_px;
    if (cx < 0 || cy < 0 || cx >= MW || cy >= MH) return;
    if (walls[cx][cy]) return;
    int dx = cx - px, dy = cy - py;
    if (dx > 1 || dx < -1 || dy > 1 || dy < -1) return;
    maze_fs_move(dx, dy);
}
