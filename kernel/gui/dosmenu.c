#include "dosmenu.h"
#include "desktop.h"
#include "wm.h"
#include "apps.h"
#include "gfx.h"
#include "uitk.h"
#include "uitk_shell.h"
#include "icons.h"
#include "pit.h"
#include "branding.h"
#include <stddef.h>

typedef void (*dos_open_fn)(void);

typedef struct {
    const char *label;
    const char *short_name;
    icon_id_t icon;
    dos_open_fn open;
} dos_prog_t;

static void dos_open_terminal(void) { terminal_open(); }

static const dos_prog_t progs[] = {
    {"COMMAND.COM", "COMMAND",  ICON_CMD,    dos_open_terminal},
    {"CUBE.EXE",    "CUBE",     ICON_CUBE,   desktop_open_cube},
    {"MAZE.EXE",    "MAZE",     ICON_MAZE,   desktop_open_maze},
    {"PLASMA.EXE",  "PLASMA",   ICON_PLASMA, app_plasma_open},
    {"STAR.EXE",    "STAR",     ICON_STAR,   app_starfield_open},
    {"MATRIX.EXE",  "MATRIX",   ICON_MATRIX, app_matrix_open},
    {"FIRE.EXE",    "FIRE",     ICON_FIRE,   app_fire_open},
    {"MANDEL.EXE",  "MANDEL",   ICON_MANDEL, app_mandel_open},
    {"CLOCK.EXE",   "CLOCK",    ICON_CLOCK,  app_clock_open},
    {"CALC.EXE",    "CALC",     ICON_CALC,   app_calc_open},
    {"NOTE.EXE",    "NOTE",     ICON_NOTE,   app_notepad_open},
    {"FILES.EXE",   "FILES",    ICON_FILES,  app_files_open},
    {"SYSMON.EXE",  "SYSMON",   ICON_SYSMON, app_sysmon_open},
    {"PAINT.EXE",   "PAINT",    ICON_PAINT,  app_paint_open},
    {"SNAKE.EXE",   "SNAKE",    ICON_SNAKE,  app_snake_open},
    {"ABOUT.EXE",   "ABOUT",    ICON_ABOUT,  app_about_open},
    {"SETUP.EXE",   "SETUP",    ICON_SETUP,  app_settings_open},
    {"CAL.EXE",     "CAL",      ICON_CAL,    app_calendar_open},
    {"ORACLE.EXE",  "ORACLE",   ICON_ORACLE, app_oracle_open},
    {"BALL.EXE",    "BALL",     ICON_BALL,   app_eightball_open},
    {"DONUT.EXE",   "DONUT",    ICON_DONUT,  app_donut_open},
    {"DVD.EXE",     "DVD",      ICON_DVD,    app_dvd_open},
    {"LIFE.EXE",    "LIFE",     ICON_LIFE,   app_life_open},
    {"TAROT.EXE",   "TAROT",    ICON_TAROT,  app_tarot_open},
    {"GLYPH.EXE",   "GLYPH",    ICON_GLYPH,  app_glyph_open},
    {"BOOTH.EXE",   "BOOTH",    ICON_BOOTH,  app_confess_open},
    {"SCOPE.EXE",   "SCOPE",    ICON_SCOPE,  app_scope_open},
    {"BELLS.EXE",   "BELLS",    ICON_BELLS,  app_bells_open},
    {"GAMES",       "GAMES",    ICON_GAMES,  0},
};

#define PROG_N ((int)(sizeof(progs) / sizeof(progs[0])))

static int sel_idx = -1;
static int hover_idx = -1;
static char status_line[48] = OS_DRIVE_PATH;

static int bar_h(void) { return 20 * GFX_SCALE; }
static int side_w(void) { return 76 * GFX_SCALE; }
static int task_h(void) { return 28 * GFX_SCALE; }

int dosmenu_menubar_height(void) { return bar_h(); }
int dosmenu_sidebar_width(void) { return side_w(); }
int dosmenu_taskbar_height(void) { return task_h(); }
int dosmenu_header_height(void) { return bar_h(); }
int dosmenu_client_bottom(void) { return GFX_HEIGHT - task_h(); }

void dosmenu_get_client_rect(int *x, int *y, int *w, int *h) {
    if (x) *x = side_w() + 6 * GFX_SCALE;
    if (y) *y = bar_h() + 6 * GFX_SCALE;
    if (w) *w = GFX_W - side_w() - 12 * GFX_SCALE;
    if (h) *h = GFX_HEIGHT - bar_h() - task_h() - 12 * GFX_SCALE;
}

static void paint_diamond_bg(int x0, int y0, int w, int h) {
    int tile = 8 * GFX_SCALE;
    if (tile < 8) tile = 8;
    for (int ty = 0; ty < h; ty += tile) {
        int th = tile;
        if (ty + th > h) th = h - ty;
        for (int tx = 0; tx < w; tx += tile) {
            int tw = tile;
            if (tx + tw > w) tw = w - tx;
            int c = (((tx / tile) + (ty / tile)) & 1) ? 3 : 11;
            gfx_fill_rect(x0 + tx, y0 + ty, tw, th, (uint8_t)c);
        }
    }
}

static void draw_clock(int x, int y) {
    uint32_t t = pit_ticks();
    char buf[20];
    int sec = (int)((t / 100) % 60);
    int min = (int)((t / 6000) % 60);
    int hr  = (int)((t / 360000) % 24);
    buf[0] = '0' + (hr / 10);
    buf[1] = '0' + (hr % 10);
    buf[2] = ':';
    buf[3] = '0' + (min / 10);
    buf[4] = '0' + (min % 10);
    buf[5] = ':';
    buf[6] = '0' + (sec / 10);
    buf[7] = '0' + (sec % 10);
    buf[8] = 0;
    gfx_draw_string(x, y, "05.31.26 ", 0, 7);
    gfx_draw_string(x + 72 * GFX_SCALE, y, buf, 0, 7);
}

static void draw_menubar(void) {
    int h = bar_h();
    gfx_fill_rect(0, 0, GFX_W, h, 7);
    uitk_bevel_out(0, 0, GFX_W, h);
    gfx_draw_string(8 * GFX_SCALE, 4 * GFX_SCALE, "Shell", 0, 7);
    gfx_draw_string(56 * GFX_SCALE, 4 * GFX_SCALE, "Directory", 0, 7);
    gfx_draw_string(140 * GFX_SCALE, 4 * GFX_SCALE, "Tools", 0, 7);
    gfx_draw_string(200 * GFX_SCALE, 4 * GFX_SCALE, "Windows", 0, 7);
    draw_clock(GFX_W - 200 * GFX_SCALE, 4 * GFX_SCALE);
}

static int icon_scale(int px) {
    int s = px / ICON_TEX_W;
    return s < 1 ? 1 : s;
}

static void draw_sidebar(void) {
    int y0 = bar_h();
    int h = GFX_HEIGHT - bar_h() - task_h();
    gfx_fill_rect(0, y0, side_w(), h, 7);
    uitk_bevel_in(0, y0, side_w(), h);
    int ix = 12 * GFX_SCALE;
    int iy = y0 + 12 * GFX_SCALE;
    int is = 28 * GFX_SCALE;
    int sc = icon_scale(is);
    icon_draw(ix, iy, sc, ICON_DRIVE, false);
    gfx_draw_string(ix, iy + is + 4, "C:", 0, 7);
    iy += is + 28 * GFX_SCALE;
    icon_draw(ix, iy, sc, ICON_FOLDER, false);
    gfx_draw_string(ix, iy + is + 4, "PLDJK", 0, 7);
    iy += is + 28 * GFX_SCALE;
    icon_draw(ix, iy, sc, ICON_GAMES, sel_idx < 0 && hover_idx < 0);
    gfx_draw_string(ix, iy + is + 4, "GAMES", 0, 7);
    iy += is + 36 * GFX_SCALE;
    icon_draw(ix, iy, sc, ICON_CMD, false);
    gfx_draw_string(ix, iy + is + 4, "Command", 0, 7);
}

static void draw_taskbar(void) {
    int y = GFX_HEIGHT - task_h();
    gfx_fill_rect(0, y, GFX_W, task_h(), 7);
    uitk_bevel_in(0, y, GFX_W, task_h());
    int tx = 8 * GFX_SCALE;
    int is = 22 * GFX_SCALE;
    int ty = y + 4 * GFX_SCALE;
    int sc = icon_scale(is);
    icon_draw(tx, ty, sc, ICON_TRASH, false);
    gfx_draw_string(tx, ty + is + 2, "Trash", 0, 7);
    tx += 56 * GFX_SCALE;
    icon_draw(tx, ty, sc, ICON_CMD, false);
    gfx_draw_string(tx, ty + is + 2, "Command", 0, 7);
    tx += 72 * GFX_SCALE;
    icon_draw(tx, ty, sc, ICON_DRIVE, false);
    gfx_draw_string(tx, ty + is + 2, "DOS", 0, 7);
    tx += 56 * GFX_SCALE;
    icon_draw(tx, ty, sc, ICON_FOLDER, false);
    gfx_draw_string(tx, ty + is + 2, "Pldjk", 0, 7);
    gfx_draw_string(8 * GFX_SCALE, y + task_h() - 12 * GFX_SCALE, status_line, 0, 7);
}

static void icon_metrics(int cx, int cy, int cw, int ch, int *cols, int *is, int *gap) {
    *gap = 12 * GFX_SCALE;
    *is = 32 * GFX_SCALE;
    *cols = cw / (80 * GFX_SCALE);
    if (*cols < 4) *cols = 4;
    if (*cols > 8) *cols = 8;
    (void)cy;
    (void)ch;
}

static int icon_at(int mx, int my, int *out_idx) {
    int cx, cy, cw, ch;
    dosmenu_get_client_rect(&cx, &cy, &cw, &ch);
    if (mx < cx || my < cy || mx >= cx + cw || my >= cy + ch)
        return 0;
    int cols, is, gap;
    icon_metrics(cx, cy, cw, ch, &cols, &is, &gap);
    int px = cx + 8 * GFX_SCALE;
    int py = cy + 24 * GFX_SCALE;
    int cell_w = 80 * GFX_SCALE;
    int cell_h = 64 * GFX_SCALE;
    int col = (mx - px) / cell_w;
    int row = (my - py) / cell_h;
    if (col < 0 || col >= cols || row < 0) return 0;
    int idx = row * cols + col;
    if (idx < 0 || idx >= PROG_N) return 0;
    int ix = px + col * cell_w;
    int iy = py + row * cell_h;
    if (mx < ix || mx >= ix + cell_w || my < iy || my >= iy + cell_h)
        return 0;
    if (out_idx) *out_idx = idx;
    return 1;
}

static void draw_icon_grid(void) {
    int cx, cy, cw, ch;
    dosmenu_get_client_rect(&cx, &cy, &cw, &ch);
    paint_diamond_bg(side_w(), bar_h(), GFX_W - side_w(), GFX_HEIGHT - bar_h() - task_h());
    uitk_bevel_out(cx, cy, cw, ch);
    gfx_fill_rect(cx + 4, cy + 4, cw - 8, ch - 8, 15);
    gfx_draw_string(cx + 12, cy + 8, OS_DRIVE_PATH, 1, 15);

    int cols, is, gap;
    icon_metrics(cx, cy, cw, ch, &cols, &is, &gap);
    int px = cx + 8 * GFX_SCALE;
    int py = cy + 24 * GFX_SCALE;
    int cell_w = 80 * GFX_SCALE;
    int cell_h = 64 * GFX_SCALE;

    for (int i = 0; i < PROG_N; i++) {
        int col = i % cols;
        int row = i / cols;
        int ix = px + col * cell_w + 8;
        int iy = py + row * cell_h;
        bool sel = (i == sel_idx) || (i == hover_idx);
        int sc = icon_scale(is);
        icon_draw(ix, iy, sc, progs[i].icon, sel);
        int lx = ix - 4;
        int ly = iy + sc * ICON_TEX_H + 4;
        if (sel) {
            int lw = 72;
            gfx_fill_rect(lx, ly, lw, 10, 0);
            gfx_draw_string(lx + 2, ly, progs[i].short_name, 15, 0);
        } else {
            gfx_draw_string(lx, ly, progs[i].short_name, 0, 15);
        }
    }
}

void dosmenu_paint(void) {
    draw_menubar();
    draw_sidebar();
    draw_icon_grid();
    draw_taskbar();
}

void dosmenu_set_hover(int mx, int my) {
    int idx = -1;
    if (icon_at(mx, my, &idx)) {
        if (idx != hover_idx)
            wm_invalidate_desktop();
        hover_idx = idx;
    } else if (hover_idx >= 0) {
        hover_idx = -1;
        wm_invalidate_desktop();
    }
}

static bool sidebar_hit(int mx, int my) {
    if (mx >= side_w() || my < bar_h() || my >= dosmenu_client_bottom())
        return false;
    int iy = bar_h() + 12 * GFX_SCALE;
    int is = 28 * GFX_SCALE;
    int step = is + 28 * GFX_SCALE;
    if (my >= iy + step * 3 && my < iy + step * 3 + is + 20) {
        terminal_open();
        return true;
    }
    return false;
}

static bool taskbar_hit(int mx, int my) {
    int y = GFX_HEIGHT - task_h();
    if (my < y) return false;
    int tx = 8 * GFX_SCALE;
    if (mx >= tx + 56 * GFX_SCALE && mx < tx + 56 * GFX_SCALE + 72 * GFX_SCALE) {
        terminal_open();
        return true;
    }
    return false;
}

static void launch(int idx) {
    if (idx < 0 || idx >= PROG_N) return;
    sel_idx = idx;
    int i = 0;
    while (progs[idx].label[i] && i < 47) { status_line[i] = progs[idx].label[i]; i++; }
    status_line[i] = 0;
    if (progs[idx].open) progs[idx].open();
}

bool dosmenu_handle_click(int mx, int my) {
    if (my < bar_h()) return true;
    if (sidebar_hit(mx, my)) return true;
    if (taskbar_hit(mx, my)) return true;
    int idx = -1;
    if (icon_at(mx, my, &idx)) {
        launch(idx);
        return true;
    }
    sel_idx = -1;
    return false;
}
