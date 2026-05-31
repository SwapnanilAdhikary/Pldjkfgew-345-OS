#include "wm.h"
#include "gfx.h"
#include "mouse.h"
#include "dosmenu.h"
#include "desktop.h"
#include "uitk_shell.h"
#include <stddef.h>

static window_t windows[WM_MAX_WINDOWS];
static int win_count;
static window_t *focused;
static int next_z = 1;

static window_t *drag_w;
static int drag_off_x, drag_off_y;
static bool desktop_dirty = true;

static bool title_is_animated(const char *t) {
    if (!t || !*t) return false;
    const char *a[] = {"PLASMA","STAR","MATRIX","FIRE","MANDEL","SNAKE","SYSMON","CUBE","LIFE","DVD","DONUT",0};
    for (int i = 0; a[i]; i++) {
        const char *p = t, *q = a[i];
        while (*p && *q && *p == *q) { p++; q++; }
        if (!*q && (*p == 0 || *p == '.')) return true;
    }
    return false;
}

void wm_invalidate_desktop(void) { desktop_dirty = true; }
bool wm_desktop_dirty(void) { return desktop_dirty; }

bool wm_is_dragging(void) { return drag_w != 0; }

bool wm_has_animated_windows(void) {
    for (int i = 0; i < win_count; i++)
        if (windows[i].visible && title_is_animated(windows[i].title))
            return true;
    return false;
}

void wm_init(void) {
    win_count = 0;
    focused = 0;
    next_z = 1;
    drag_w = 0;
    desktop_dirty = true;
    for (int i = 0; i < WM_MAX_WINDOWS; i++)
        windows[i].visible = false;
}

int wm_title_height(void) { return 18 * GFX_SCALE; }

int wm_frame_inset(void) { return 3 * GFX_SCALE; }

int wm_status_height(void) { return 18 * GFX_SCALE; }

window_t *wm_create(int x, int y, int ww, int hh, const char *title,
                    win_draw_fn draw, win_key_fn key, win_click_fn click) {
    if (win_count >= WM_MAX_WINDOWS) return 0;
    window_t *w = &windows[win_count++];
    w->x = x; w->y = y; w->w = ww; w->h = hh;
    w->visible = true;
    w->focused = false;
    w->closable = true;
    w->z_order = 0;
    w->draw = draw;
    w->on_key = key;
    w->on_scancode = 0;
    w->on_click = click;
    w->user_id = 0;
    int i = 0;
    while (title && title[i] && i < 23) { w->title[i] = title[i]; i++; }
    w->title[i] = 0;
    wm_focus(w);
    return w;
}

void wm_destroy(window_t *w) {
    if (!w) return;
    if (drag_w == w) drag_w = 0;
    w->visible = false;
    if (focused == w) focused = 0;
}

void wm_focus(window_t *w) {
    for (int i = 0; i < win_count; i++)
        windows[i].focused = false;
    if (w) {
        w->focused = true;
        w->z_order = next_z++;
        focused = w;
    }
}

window_t *wm_focused(void) { return focused; }

static int title_h(void) { return wm_title_height(); }
static int fr(void) { return wm_frame_inset(); }
static int st(void) { return wm_status_height(); }

static int drag_max_y(void) { return dosmenu_client_bottom(); }

bool wm_close_button_hit(window_t *w, int mx, int my) {
    if (!w || !w->closable) return false;
    int ty = title_h();
    int bs = 14 * GFX_SCALE;
    int bx = w->x + w->w - bs - 4;
    int by = w->y + 2;
    return mx >= bx && mx < bx + bs && my >= by && my < by + bs;
}

static bool wm_sys_button_hit(window_t *w, int mx, int my, int which) {
    int ty = title_h();
    int bs = 14 * GFX_SCALE;
    int bx = w->x + w->w - (which + 2) * (bs + 2) - 4;
    int by = w->y + 2;
    return mx >= bx && mx < bx + bs && my >= by && my < by + bs;
}

void wm_close_window(window_t *w) {
    if (!w || !w->closable) return;
    wm_destroy(w);
    desktop_on_window_closed(w);
    if (desktop_term_window && desktop_term_window->visible)
        wm_focus(desktop_term_window);
}

static void draw_title_button(int bx, int by, int bs, const char *glyph) {
    uitk_bevel_out(bx, by, bs, bs);
    if (glyph && glyph[0] == 'X') {
        gfx_draw_line(bx + 3, by + 3, bx + bs - 4, by + bs - 4, 0);
        gfx_draw_line(bx + bs - 4, by + 3, bx + 3, by + bs - 4, 0);
    } else if (glyph && glyph[0] == '_') {
        gfx_draw_line(bx + 3, by + bs - 5, bx + bs - 4, by + bs - 5, 0);
    } else {
        gfx_draw_rect(bx + 4, by + 4, bs - 8, bs - 8, 0);
    }
}

static void draw_window(window_t *w) {
    int ty = title_h();
    int f = fr();
    int sh = st();

    gfx_fill_rect(w->x + 2, w->y + 2, w->w, w->h, 8);
    uitk_bevel_out(w->x, w->y, w->w, w->h);

    gfx_fill_rect(w->x + f, w->y + ty, w->w - 2 * f, w->h - ty - sh - f, 15);

    gfx_fill_rect(w->x + f, w->y + 2, w->w - 2 * f, ty - 2, w->focused ? 1 : 9);
    gfx_draw_string(w->x + f + 4, w->y + 4, w->title, 15, w->focused ? 1 : 9);

    int bs = 14 * GFX_SCALE;
    if (w->closable) {
        draw_title_button(w->x + w->w - bs - 4, w->y + 2, bs, "X");
        draw_title_button(w->x + w->w - 2 * (bs + 2) - 4, w->y + 2, bs, "_");
        draw_title_button(w->x + w->w - 3 * (bs + 2) - 4, w->y + 2, bs, "#");
    }

    int sy = w->y + w->h - sh - f;
    gfx_fill_rect(w->x + f, sy, w->w - 2 * f, sh, 7);
    uitk_bevel_in(w->x + f, sy, w->w - 2 * f, sh);
    gfx_draw_string(w->x + f + 6, sy + 4, w->title, 0, 7);

    if (w->draw) {
        window_t tmp = *w;
        tmp.x += f;
        tmp.y += ty + f;
        tmp.w -= 2 * f;
        tmp.h -= ty + sh + 2 * f;
        w->draw(&tmp);
    }
}

int wm_visible_count(void) {
    int n = 0;
    for (int i = 0; i < win_count; i++)
        if (windows[i].visible) n++;
    return n;
}

void wm_composite(bool paint_desktop, bool paint_windows) {
    if (paint_desktop)
        mouse_pointer_forget();
    else
        mouse_pointer_erase();

    if (paint_desktop) {
        dosmenu_paint();
        desktop_dirty = false;
    }

    if (paint_windows) {
        for (int z = 1; z < next_z; z++)
            for (int i = 0; i < win_count; i++)
                if (windows[i].visible && windows[i].z_order == z)
                    draw_window(&windows[i]);
    }

    mouse_pointer_draw();
}

window_t *wm_window_at(int mx, int my) {
    int best_z = -1;
    window_t *hit = 0;
    for (int i = 0; i < win_count; i++) {
        window_t *w = &windows[i];
        if (!w->visible) continue;
        if (mx >= w->x && mx < w->x + w->w && my >= w->y && my < w->y + w->h) {
            if (w->z_order > best_z) {
                best_z = w->z_order;
                hit = w;
            }
        }
    }
    return hit;
}

bool wm_handle_key(char c) {
    if (focused && focused->on_key) {
        focused->on_key(focused, c);
        return true;
    }
    return false;
}

bool wm_handle_click(int mx, int my) {
    window_t *w = wm_window_at(mx, my);
    if (!w) {
        drag_w = 0;
        return false;
    }
    wm_focus(w);
    wm_invalidate_desktop();
    if (wm_close_button_hit(w, mx, my)) {
        wm_close_window(w);
        drag_w = 0;
        return true;
    }
    if (wm_sys_button_hit(w, mx, my, 1) || wm_sys_button_hit(w, mx, my, 2))
        return true;

    int ty = title_h();
    if (my < w->y + ty) {
        drag_w = w;
        drag_off_x = mx - w->x;
        drag_off_y = my - w->y;
        return true;
    }
    int f = fr();
    int sh = st();
    if (my >= w->y + w->h - sh - f) {
        drag_w = 0;
        return true;
    }
    drag_w = 0;
    if (w->on_click) {
        int cx = mx - w->x - f;
        int cy = my - (w->y + ty + f);
        w->on_click(w, cx, cy);
        return true;
    }
    return true;
}

void wm_update_pointer(int mx, int my) {
    if (!drag_w || !mouse_left_down()) {
        if (!mouse_left_down()) drag_w = 0;
        return;
    }
    int nx = mx - drag_off_x;
    int ny = my - drag_off_y;
    int max_y = drag_max_y() - drag_w->h;
    if (max_y < 0) max_y = 0;
    if (nx < dosmenu_sidebar_width()) nx = dosmenu_sidebar_width();
    if (ny < dosmenu_menubar_height()) ny = dosmenu_menubar_height();
    if (nx + drag_w->w > GFX_W) nx = GFX_W - drag_w->w;
    if (ny > max_y) ny = max_y;
    drag_w->x = nx;
    drag_w->y = ny;
    wm_invalidate_desktop();
}
