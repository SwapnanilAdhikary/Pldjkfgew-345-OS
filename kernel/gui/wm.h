#ifndef WM_H
#define WM_H

#include <stdint.h>
#include <stdbool.h>
#include "isr.h"

#define WM_MAX_WINDOWS 24

typedef struct window window_t;

typedef void (*win_draw_fn)(window_t *w);
typedef void (*win_key_fn)(window_t *w, char c);
typedef void (*win_click_fn)(window_t *w, int mx, int my);
typedef void (*win_scan_fn)(window_t *w, uint8_t sc);

struct window {
    int x, y, w, h;
    char title[24];
    bool visible;
    bool focused;
    bool closable;
    int z_order;
    win_draw_fn draw;
    win_key_fn on_key;
    win_scan_fn on_scancode;
    win_click_fn on_click;
    int user_id;
};

void wm_init(void);
window_t *wm_create(int x, int y, int ww, int hh, const char *title,
                  win_draw_fn draw, win_key_fn key, win_click_fn click);
bool wm_close_button_hit(window_t *w, int mx, int my);
void wm_close_window(window_t *w);
void wm_destroy(window_t *w);
void wm_focus(window_t *w);
window_t *wm_focused(void);
void wm_composite(bool paint_desktop, bool paint_windows);
void wm_invalidate_desktop(void);
bool wm_desktop_dirty(void);
bool wm_has_animated_windows(void);
bool wm_is_dragging(void);
bool wm_handle_key(char c);
bool wm_handle_click(int mx, int my);
void wm_update_pointer(int mx, int my);
int wm_title_height(void);
int wm_frame_inset(void);
int wm_status_height(void);
window_t *wm_window_at(int mx, int my);
int wm_visible_count(void);

#endif
