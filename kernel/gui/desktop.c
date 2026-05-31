#include "desktop.h"
#include "dosmenu.h"
#include "wm.h"
#include "gfx.h"
#include "apps.h"
#include "keyboard.h"
#include "mouse.h"
#include "haiku.h"
#include "commands.h"
#include "weird/music_log.h"
#include "weird/cube_ps.h"
#include "weird/maze_fs.h"
#include "weird/oracle.h"
#include "pit.h"
#include "branding.h"
#include <stddef.h>

static window_t *term_w, *cube_w, *maze_w;
static bool term_welcome;
static uint8_t bg_color = 1;
static bool sound_on = true;

window_t *desktop_term_window;

uint8_t desktop_bg_color(void) { return bg_color; }
bool desktop_sound_enabled(void) { return sound_on; }
void desktop_set_sound(bool on) { sound_on = on; }
void desktop_cycle_bg(void) { bg_color = (uint8_t)((bg_color + 1) & 15); if (!bg_color) bg_color = 1; }

bool gui_terminal_focused(void) {
    window_t *f = wm_focused();
    return term_w && term_w->visible && f == term_w;
}

void desktop_on_window_closed(window_t *w) {
    if (w == term_w) { term_w = 0; desktop_term_window = 0; term_welcome = false; }
    if (w == cube_w) cube_w = 0;
    if (w == maze_w) maze_w = 0;
    app_on_window_closed(w);
    app_tools_on_window_closed(w);
    app_games_on_window_closed(w);
    app_oracle_on_window_closed(w);
}

static bool app_wants_scancode(uint8_t sc) {
    return sc == 0x48 || sc == 0x50 || sc == 0x4B || sc == 0x4D ||
           (sc >= 0x3B && sc <= 0x44);
}

static void desktop_keys(char c, uint8_t sc) {
    window_t *f = wm_focused();
    if (c == 27 || sc == 0x01) {
        if (f && f->closable)
            wm_close_window(f);
        return;
    }
    if (f && f != term_w) {
        if (f->on_key && (c == '\n' || c == '\b' || (c >= 32 && c < 127))) {
            f->on_key(f, c);
            return;
        }
        if (f->on_scancode && (app_wants_scancode(sc) || sc == 0x39)) {
            f->on_scancode(f, sc);
            return;
        }
        return;
    }
    if (f == maze_w) {
        if (sc == 0x48) maze_fs_move(0, -1);
        else if (sc == 0x50) maze_fs_move(0, 1);
        else if (sc == 0x4B) maze_fs_move(-1, 0);
        else if (sc == 0x4D) maze_fs_move(1, 0);
    }
}

static void term_draw(window_t *w) {
    gcon_bind(w->x, w->y, w->w, w->h);
    if (term_welcome) {
        term_welcome = false;
        gcon_set_color(11, 0);
        gcon_puts("COMMAND.COM - " OS_NAME " Haiku Shell\n");
        gcon_set_color(7, 0);
        gcon_puts("Type help for commands. 5-7-5 haiku optional.\n");
        gcon_puts("Close window when done.\n");
        gcon_puts(OS_SHELL_PROMPT);
    }
    gcon_redraw();
}

static void term_key(window_t *w, char c) { (void)w; (void)c; }

static void cube_draw(window_t *w) {
    cube_ps_render_to(w->x, w->y, w->w, w->h, 6);
}

static void maze_draw(window_t *w) {
    maze_fs_set_viewport(w->x, w->y, w->w, w->h);
    maze_fs_render();
}

static void maze_key(window_t *w, char c) { (void)w; (void)c; }

static void maze_click(window_t *w, int mx, int my) {
    maze_fs_click_at(w->x + wm_frame_inset() + mx,
                     w->y + wm_title_height() + wm_frame_inset() + my);
}

void terminal_open(void) {
    if (term_w && term_w->visible) {
        wm_focus(term_w);
        return;
    }
    int ww = GFX_W / 2;
    int wh = GFX_HEIGHT / 2;
    if (ww < 480) ww = GFX_W - 48;
    if (wh < 320) wh = GFX_HEIGHT / 2;
    int cx, cy, cw, ch;
    dosmenu_get_client_rect(&cx, &cy, &cw, &ch);
    int tx = cx + (cw - ww) / 2;
    int ty = cy + (ch - wh) / 3;
    if (tx < (int)dosmenu_sidebar_width()) tx = dosmenu_sidebar_width() + 8;
    if (ty < dosmenu_menubar_height()) ty = dosmenu_menubar_height() + 8;

    term_w = wm_create(tx, ty, ww, wh, "COMMAND.COM", term_draw, term_key, 0);
    desktop_term_window = term_w;
    term_w->closable = true;
    term_welcome = true;
    wm_focus(term_w);
}

void desktop_open_cube(void) {
    if (!cube_w)
        cube_w = wm_create(120, 80, 520, 400, "CUBE.EXE", cube_draw, 0, 0);
    else
        wm_focus(cube_w);
}

void desktop_open_maze(void) {
    if (!maze_w)
        maze_w = wm_create(140, 100, 520, 400, "MAZE.EXE", maze_draw, maze_key, maze_click);
    else
        wm_focus(maze_w);
}

void desktop_run(void) {
    wm_init();
    gfx_init();
    mouse_set_pos(GFX_W / 2, GFX_HEIGHT / 2);
    keyboard_set_hook(desktop_keys);
    keyboard_set_term_focus(gui_terminal_focused);
    maze_fs_reset();

    static int last_mx = -1, last_my = -1;
    static uint32_t last_clock;
    bool first_frame = true;

    for (;;) {
        keyboard_poll();
        mouse_poll();

        int mx = mouse_x(), my = mouse_y();
        dosmenu_set_hover(mx, my);
        wm_update_pointer(mx, my);

        if (mouse_left_clicked()) {
            mouse_consume_click();
            if (!wm_handle_click(mx, my))
                dosmenu_handle_click(mx, my);
        }

        while (keyboard_has_line()) {
            char line[128];
            keyboard_read_line(line, sizeof(line));
            if (!term_w || !term_w->visible)
                continue;
            wm_focus(term_w);
            bool ran = commands_dispatch(line);
            if (!ran && line[0] && !haiku_validate_line(line)) {
                gcon_set_color(12, 0);
                gcon_puts("\n");
                gcon_puts(haiku_error_poem());
                gcon_set_color(7, 0);
                music_log_printk(3);
            } else if (ran || haiku_validate_line(line)) {
                music_log_printk(0);
            }
            gcon_puts("\n" OS_SHELL_PROMPT);
        }

        bool moved = mx != last_mx || my != last_my;
        bool anim = wm_has_animated_windows();
        uint32_t now = pit_ticks();
        bool clock_tick = (now / 100) != (last_clock / 100);
        if (clock_tick)
            wm_invalidate_desktop();

        bool paint_desktop = wm_desktop_dirty();
        bool paint_windows = first_frame || anim || paint_desktop ||
                             wm_is_dragging();
        bool frame = first_frame || paint_windows || moved;

        if (frame) {
            wm_composite(paint_desktop, paint_windows);
            gfx_present();
            last_mx = mx;
            last_my = my;
            if (clock_tick)
                last_clock = now;
            first_frame = false;
        }

        __asm__ volatile("sti; hlt");
    }
}
