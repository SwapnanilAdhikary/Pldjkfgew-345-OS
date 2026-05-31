#include "apps.h"
#include "gfx.h"
#include "wm.h"
#include "wm.h"
#include "uitk.h"
#include "pit.h"
#include "mouse.h"
#include "sigilfs.h"
#include "desktop.h"
#include "mm/pmm.h"
#include "weird/music_log.h"
#include "weird/trig.h"
#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>

static window_t *clock_w, *calc_w, *note_w, *files_w, *sys_w;
static window_t *paint_w, *snake_w, *about_w, *set_w, *cal_w;

/* --- Clock --- */
static void clock_draw(window_t *w) {
    uint32_t t = pit_ticks();
    char buf[32];
    gfx_fill_rect(w->x, w->y, w->w, w->h, 1);
    uitk_utoa(t / 100, buf, sizeof(buf));
    gfx_draw_string(w->x + 20, w->y + 20, "Desk Clock", 14, 1);
    gfx_draw_string(w->x + 20, w->y + 50, "ticks:", 7, 1);
    gfx_draw_string(w->x + 90, w->y + 50, buf, 15, 1);
    int cx = w->x + w->w / 2, cy = w->y + w->h / 2 + 20;
    int r = 60;
    for (int i = 0; i < 12; i++) {
        int a = (int)((t / 8 + i * 21) & 255);
        int px = cx + (trig_sin(a) * r) / 256;
        int py = cy + (trig_cos(a) * r) / 256;
        gfx_put_pixel(px, py, 14);
    }
    gfx_fill_rect(cx - 3, cy - 3, 7, 7, 12);
}
void app_clock_open(void) {
    if (!clock_w) clock_w = wm_create(60, 50, 400, 320, "Clock", clock_draw, 0, 0);
    else wm_focus(clock_w);
}

/* --- Calculator --- */
static char calc_disp[16] = "0";
static int calc_a, calc_b, calc_op;
static bool calc_new = true;

static void calc_show(window_t *w) {
    gfx_fill_rect(w->x, w->y, w->w, w->h, 7);
    gfx_draw_string(w->x + 12, w->y + 12, calc_disp, 0, 7);
    const char *keys[] = {"7","8","9","/","4","5","6","*","1","2","3","-","0","C","=","+"};
    int kw = 48, kh = 32, kx0 = w->x + 12, ky0 = w->y + 48;
    for (int i = 0; i < 16; i++) {
        int kx = kx0 + (i % 4) * (kw + 6);
        int ky = ky0 + (i / 4) * (kh + 6);
        uitk_btn(w, kx, ky, kw, kh, keys[i], false);
    }
}
static void calc_draw(window_t *w) { calc_show(w); }
static void calc_press(const char *k) {
    if (k[0] == 'C') { calc_disp[0]='0'; calc_disp[1]=0; calc_new=true; return; }
    if (k[0] == '=') {
        int r = calc_a;
        if (calc_op == '+') r = calc_a + calc_b;
        else if (calc_op == '-') r = calc_a - calc_b;
        else if (calc_op == '*') r = calc_a * calc_b;
        else if (calc_op == '/') r = calc_b ? calc_a / calc_b : 0;
        uitk_itoa(r, calc_disp, sizeof(calc_disp));
        calc_new = true;
        return;
    }
    if (k[0] >= '0' && k[0] <= '9') {
        if (calc_new) { calc_a = k[0]-'0'; calc_new=false; }
        else calc_a = calc_a * 10 + (k[0]-'0');
        uitk_itoa(calc_a, calc_disp, sizeof(calc_disp));
        return;
    }
    calc_op = k[0]; calc_b = calc_a; calc_new = true;
}
static void calc_click(window_t *w, int mx, int my) {
    (void)w;
    const char *keys[] = {"7","8","9","/","4","5","6","*","1","2","3","-","0","C","=","+"};
    int kw = 48, kh = 32, kx0 = 12, ky0 = 48;
    for (int i = 0; i < 16; i++) {
        int kx = kx0 + (i % 4) * (kw + 6);
        int ky = ky0 + (i / 4) * (kh + 6);
        if (uitk_btn_hit(kx, ky, kw, kh, mx, my)) { calc_press(keys[i]); return; }
    }
}
void app_calc_open(void) {
    if (!calc_w) calc_w = wm_create(80, 70, 280, 260, "Calc", calc_draw, 0, calc_click);
    else wm_focus(calc_w);
}

/* --- Notepad --- */
#define NOTE_COLS 56
#define NOTE_LINE_H 12
static char note_buf[2048];
static int note_len;
static int note_caret;
static int note_scroll;
static int note_status_until;
static char note_status[28] = "F2 save | click caret";

static void note_set_status(const char *msg) {
    int i = 0;
    while (msg && msg[i] && i < 27) { note_status[i] = msg[i]; i++; }
    note_status[i] = 0;
    note_status_until = (int)(pit_ticks() + 150);
}

static void note_clamp_caret(void) {
    if (note_caret < 0) note_caret = 0;
    if (note_caret > note_len) note_caret = note_len;
}

static void note_insert_at(int pos, char c) {
    if (note_len >= (int)sizeof(note_buf) - 2 || pos < 0 || pos > note_len) return;
    for (int i = note_len; i > pos; i--) note_buf[i] = note_buf[i - 1];
    note_buf[pos] = c;
    note_len++;
    note_buf[note_len] = 0;
    note_caret = pos + 1;
}

static void note_delete_before(void) {
    if (note_caret <= 0) return;
    int pos = note_caret - 1;
    for (int i = pos; i < note_len; i++) note_buf[i] = note_buf[i + 1];
    note_len--;
    note_buf[note_len] = 0;
    note_caret = pos;
}

static int note_row_of_pos(int pos) {
    int row = 0, col = 0;
    for (int i = 0; i < pos && note_buf[i]; i++) {
        if (note_buf[i] == '\n') { row++; col = 0; }
        else if (++col >= NOTE_COLS) { row++; col = 0; }
    }
    return row;
}

static void note_sync_scroll(void) {
    int row = note_row_of_pos(note_caret);
    int visible = 20;
    if (row < note_scroll) note_scroll = row;
    if (row >= note_scroll + visible) note_scroll = row - visible + 1;
    if (note_scroll < 0) note_scroll = 0;
}

static void note_draw(window_t *w) {
    int cell = 8 * gfx_font_scale;
    if (cell < 8) cell = 8;
    gfx_fill_rect(w->x, w->y, w->w, w->h, 7);
    int line = 0, col = 0;
    int cy = w->y + 8;
    int caret_x = w->x + 8, caret_y = cy;
    for (int i = 0; i <= note_len; i++) {
        bool at_caret = (i == note_caret);
        if (i < note_len && note_buf[i] != '\n') {
            if (line >= note_scroll && line < note_scroll + 24) {
                int px = w->x + 8 + col * cell;
                int py = w->y + 8 + (line - note_scroll) * NOTE_LINE_H;
                if (at_caret) { caret_x = px; caret_y = py; }
                gfx_draw_char(px, py, note_buf[i], 0, 7);
            } else if (at_caret) {
                caret_x = w->x + 8 + col * cell;
                caret_y = w->y + 8 + (line - note_scroll) * NOTE_LINE_H;
            }
            col++;
            if (col >= NOTE_COLS) { line++; col = 0; }
        } else {
            if (at_caret && line >= note_scroll && line < note_scroll + 24) {
                caret_x = w->x + 8 + col * cell;
                caret_y = w->y + 8 + (line - note_scroll) * NOTE_LINE_H;
            }
            if (i < note_len && note_buf[i] == '\n') { line++; col = 0; }
            if (i < note_len) continue;
            break;
        }
    }
    if ((int)pit_ticks() < note_status_until)
        gfx_draw_string(w->x + 8, w->y + w->h - 22, note_status, 10, 7);
    else
        gfx_draw_string(w->x + 8, w->y + w->h - 22, "F2 save NOTE1 | arrows move", 8, 7);
    if (note_w && note_w->focused && ((pit_ticks() / 25) & 1))
        gfx_fill_rect(caret_x, caret_y, 2, cell, 0);
}

static void note_key(window_t *w, char c) {
    (void)w;
    note_clamp_caret();
    if (c == '\b') { note_delete_before(); note_sync_scroll(); return; }
    if (c == '\n') { note_insert_at(note_caret, '\n'); note_sync_scroll(); return; }
    if (c >= 32 && c < 127) { note_insert_at(note_caret, c); note_sync_scroll(); }
}

static void note_caret_move(int dir) {
    note_clamp_caret();
    if (dir < 0 && note_caret > 0) note_caret--;
    else if (dir > 0 && note_caret < note_len) note_caret++;
    note_sync_scroll();
}

static void note_click(window_t *w, int mx, int my) {
    if (mx < 8 || my < 8) return;
    int cell = 8 * gfx_font_scale;
    if (cell < 8) cell = 8;
    int col = (mx - 8) / cell;
    int row = (my - 8) / NOTE_LINE_H + note_scroll;
    if (col < 0) col = 0;
    if (col > NOTE_COLS) col = NOTE_COLS;
    int line = 0, c = 0, best = 0;
    for (int i = 0; i <= note_len; i++) {
        if (line == row && c == col) { note_caret = i; note_sync_scroll(); return; }
        if (line > row) { note_caret = best; note_sync_scroll(); return; }
        best = i;
        if (i >= note_len) break;
        if (note_buf[i] == '\n') { line++; c = 0; }
        else if (++c >= NOTE_COLS) { line++; c = 0; }
    }
    note_caret = note_len;
    note_sync_scroll();
}

static void note_scan(window_t *w, uint8_t sc) {
    (void)w;
    if (sc == 0x3C) {
        sigilfs_create("NOTE1", note_buf, (size_t)note_len);
        note_set_status("Saved to NOTE1");
        if (desktop_sound_enabled()) music_log_printk(0);
        return;
    }
    if (sc == 0x48) { note_caret_move(-NOTE_COLS); return; }
    if (sc == 0x50) { note_caret_move(NOTE_COLS); return; }
    if (sc == 0x4B) { note_caret_move(-1); return; }
    if (sc == 0x4D) { note_caret_move(1); return; }
}

void app_notepad_open(void) {
    if (!note_w) {
        size_t n = 0;
        sigilfs_read("NOTE1", note_buf, sizeof(note_buf)-1, &n);
        note_buf[n] = 0; note_len = (int)n;
        note_caret = note_len;
        note_scroll = 0;
        note_w = wm_create(100, 60, 520, 400, "Notepad", note_draw, note_key, note_click);
        note_w->on_scancode = note_scan;
    } else wm_focus(note_w);
}

/* --- Files --- */
static char file_list[12][5];
static size_t file_n;
static int file_sel;

static void files_draw(window_t *w) {
    sigilfs_list_chamber((char *)sigilfs_current_chamber(), file_list, 12, &file_n);
    gfx_fill_rect(w->x, w->y, w->w, w->h, 1);
    gfx_draw_string(w->x + 12, w->y + 12, "SigilFS Browser", 14, 1);
    for (size_t i = 0; i < file_n && i < 12; i++) {
        int y = w->y + 36 + (int)i * 20;
        gfx_fill_rect(w->x + 10, y, w->w - 20, 18, (int)i == file_sel ? 11 : 9);
        char row[8] = {file_list[i][0],file_list[i][1],file_list[i][2],
                       file_list[i][3],file_list[i][4],0,0,0};
        gfx_draw_string(w->x + 16, y + 4, row, 15, (int)i == file_sel ? 11 : 9);
    }
}
static void files_click(window_t *w, int mx, int my) {
    (void)w;
    int row = (my - 24) / 20;
    if (row < 0 || (size_t)row >= file_n) return;
    file_sel = row;
    size_t n = 0;
    sigilfs_read(file_list[file_sel], note_buf, sizeof(note_buf)-1, &n);
    note_buf[n] = 0; note_len = (int)n;
    app_notepad_open();
}
void app_files_open(void) {
    if (!files_w) files_w = wm_create(120, 80, 360, 300, "Files", files_draw, 0, files_click);
    else wm_focus(files_w);
}

/* --- SysMon --- */
static uint32_t last_ticks, last_frames, fps;
static void sys_draw(window_t *w) {
    last_frames++;
    uint32_t now = pit_ticks();
    if (now - last_ticks >= 100) { fps = last_frames; last_frames = 0; last_ticks = now; }
    uint32_t tp, up;
    pmm_get_stats(&tp, &up);
    char b[24];
    gfx_fill_rect(w->x, w->y, w->w, w->h, 1);
    gfx_draw_string(w->x + 12, w->y + 12, "SysMon", 11, 1);
    gfx_draw_string(w->x + 12, w->y + 40, "FPS ~", 7, 1);
    uitk_utoa(fps, b, sizeof(b)); gfx_draw_string(w->x + 80, w->y + 40, b, 15, 1);
    gfx_draw_string(w->x + 12, w->y + 64, "ticks", 7, 1);
    uitk_utoa(now, b, sizeof(b)); gfx_draw_string(w->x + 80, w->y + 64, b, 15, 1);
    gfx_draw_string(w->x + 12, w->y + 88, "pages used", 7, 1);
    uitk_utoa(up, b, sizeof(b)); gfx_draw_string(w->x + 120, w->y + 88, b, 15, 1);
    uitk_utoa(tp, b, sizeof(b));
    gfx_draw_string(w->x + 12, w->y + 112, "pages total", 7, 1);
    gfx_draw_string(w->x + 120, w->y + 112, b, 15, 1);
    uitk_itoa(wm_visible_count(), b, sizeof(b));
    gfx_draw_string(w->x + 12, w->y + 136, "windows", 7, 1);
    gfx_draw_string(w->x + 120, w->y + 136, b, 15, 1);
}
void app_sysmon_open(void) {
    if (!sys_w) sys_w = wm_create(140, 90, 360, 280, "SysMon", sys_draw, 0, 0);
    else wm_focus(sys_w);
}

/* --- Paint --- */
#define PW 160
#define PH 120
static uint8_t paint_canvas[PW * PH];
static uint8_t paint_color = 2;

static void paint_draw(window_t *w) {
    gfx_fill_rect(w->x, w->y, w->w, w->h, 7);
    int sx = w->x + 10, sy = w->y + 10;
    int scale = 2;
    for (int j = 0; j < PH; j++)
        for (int i = 0; i < PW; i++)
            gfx_fill_rect(sx + i * scale, sy + j * scale, scale, scale, paint_canvas[j * PW + i]);
    if (mouse_left_down()) {
        int mx = mouse_x() - sx, my = mouse_y() - sy;
        if (mx >= 0 && my >= 0 && mx < PW * scale && my < PH * scale) {
            int px = mx / scale, py = my / scale;
            paint_canvas[py * PW + px] = paint_color;
        }
    }
    gfx_draw_string(w->x + 10, w->y + w->h - 24, "0-9 color C clear", 8, 7);
}
static void paint_key(window_t *w, char c) {
    (void)w;
    if (c >= '0' && c <= '9') paint_color = (uint8_t)(c - '0');
    if (c == 'c' || c == 'C')
        for (int i = 0; i < PW * PH; i++) paint_canvas[i] = 7;
}
void app_paint_open(void) {
    if (!paint_w) {
        for (int i = 0; i < PW * PH; i++) paint_canvas[i] = 7;
        paint_w = wm_create(160, 100, 360, 300, "Paint", paint_draw, paint_key, 0);
    } else wm_focus(paint_w);
}

/* --- Snake --- */
#define SW 20
#define SH 15
static int snake_x[128], snake_y[128], snake_len = 4, snake_dir = 1;
static int food_x = 10, food_y = 7;

static void snake_reset(void) {
    snake_len = 4; snake_dir = 1;
    for (int i = 0; i < snake_len; i++) { snake_x[i] = 8 - i; snake_y[i] = 7; }
    food_x = 12; food_y = 7;
}
static void snake_step(void) {
    static uint32_t last;
    if (pit_ticks() - last < 8) return;
    last = pit_ticks();
    int hx = snake_x[0], hy = snake_y[0];
    if (snake_dir == 0) hy--;
    else if (snake_dir == 1) hy++;
    else if (snake_dir == 2) hx--;
    else hx++;
    if (hx < 0) hx = SW - 1; if (hx >= SW) hx = 0;
    if (hy < 0) hy = SH - 1; if (hy >= SH) hy = 0;
    for (int i = snake_len; i > 0; i--) { snake_x[i] = snake_x[i-1]; snake_y[i] = snake_y[i-1]; }
    snake_x[0] = hx; snake_y[0] = hy;
    if (hx == food_x && hy == food_y) {
        if (snake_len < 120) snake_len++;
        food_x = (int)(uitk_prng() % SW); food_y = (int)(uitk_prng() % SH);
        if (desktop_sound_enabled()) music_log_printk(0);
    } else if (snake_len > 4) snake_len--;
}
static void snake_draw(window_t *w) {
    snake_step();
    int cs = 14;
    gfx_fill_rect(w->x, w->y, w->w, w->h, 1);
    for (int i = 0; i < snake_len; i++)
        gfx_fill_rect(w->x + 8 + snake_x[i]*cs, w->y + 8 + snake_y[i]*cs, cs-1, cs-1, 10);
    gfx_fill_rect(w->x + 8 + food_x*cs, w->y + 8 + food_y*cs, cs-1, cs-1, 12);
}
static void snake_scan(window_t *w, uint8_t sc) {
    (void)w;
    if (sc == 0x48 && snake_dir != 1) snake_dir = 0;
    else if (sc == 0x50 && snake_dir != 0) snake_dir = 1;
    else if (sc == 0x4B && snake_dir != 3) snake_dir = 2;
    else if (sc == 0x4D && snake_dir != 2) snake_dir = 3;
}
void app_snake_open(void) {
    if (!snake_w) {
        snake_reset();
        snake_w = wm_create(180, 80, 320, 280, "Snake", snake_draw, 0, 0);
        snake_w->on_scancode = snake_scan;
    } else wm_focus(snake_w);
}

/* --- About --- */
static void about_draw(window_t *w) {
    gfx_fill_rect(w->x, w->y, w->w, w->h, 3);
    gfx_draw_string(w->x + 20, w->y + 24, "Pldjkfgew@345 OS", 14, 3);
    gfx_draw_string(w->x + 20, w->y + 56, "GEOS-style desktop shell", 7, 3);
    gfx_draw_string(w->x + 20, w->y + 88, "Haiku shell + SigilFS", 7, 3);
    gfx_draw_string(w->x + 20, w->y + 120, "Made with holy weirdness", 15, 3);
}
void app_about_open(void) {
    if (!about_w) about_w = wm_create(200, 100, 400, 260, "About", about_draw, 0, 0);
    else wm_focus(about_w);
}

/* --- Settings --- */
static void set_draw(window_t *w) {
    gfx_fill_rect(w->x, w->y, w->w, w->h, 7);
    gfx_draw_string(w->x + 12, w->y + 16, "System Settings", 4, 7);
    uitk_btn(w, w->x+12, w->y+48, 200, 28, "Cycle BG color", false);
    uitk_btn(w, w->x+12, w->y+88, 200, 28, desktop_sound_enabled()?"Sound: ON":"Sound: OFF", false);
    uitk_btn(w, w->x+12, w->y+128, 200, 28, "Font scale +1", false);
}
static void set_click(window_t *w, int mx, int my) {
    (void)w;
    if (uitk_btn_hit(12, 48, 200, 28, mx, my)) desktop_cycle_bg();
    else if (uitk_btn_hit(12, 88, 200, 28, mx, my))
        desktop_set_sound(!desktop_sound_enabled());
    else if (uitk_btn_hit(12, 128, 200, 28, mx, my)) {
        extern int gfx_font_scale;
        if (gfx_font_scale < 4) gfx_font_scale++;
    }
}
void app_settings_open(void) {
    if (!set_w) set_w = wm_create(220, 110, 280, 220, "Settings", set_draw, 0, set_click);
    else wm_focus(set_w);
}

/* --- Calendar --- */
static void cal_draw(window_t *w) {
    gfx_fill_rect(w->x, w->y, w->w, w->h, 1);
    gfx_draw_string(w->x + 16, w->y + 12, "May 2026", 14, 1);
    const char *days = "SMTWTFS";
    for (int i = 0; i < 7; i++)
        gfx_draw_char(w->x + 16 + i * 28, w->y + 40, days[i], 15, 1);
    int day = (int)((pit_ticks() / 200) % 28) + 1;
    for (int d = 1; d <= 28; d++) {
        int col = (d + 5) % 7, row = (d + 5) / 7;
        char ch = (char)('0' + (d % 10));
        uint8_t fg = (d == day) ? 0 : 15;
        uint8_t bg = (d == day) ? 14 : 1;
        gfx_draw_char(w->x + 16 + col * 28, w->y + 60 + row * 22, ch, fg, bg);
    }
}
void app_calendar_open(void) {
    if (!cal_w) cal_w = wm_create(240, 120, 320, 280, "Calendar", cal_draw, 0, 0);
    else wm_focus(cal_w);
}

void app_tools_on_window_closed(window_t *w) {
    if (w == clock_w) clock_w = 0;
    if (w == calc_w) calc_w = 0;
    if (w == note_w) note_w = 0;
    if (w == files_w) files_w = 0;
    if (w == sys_w) sys_w = 0;
    if (w == paint_w) paint_w = 0;
    if (w == snake_w) snake_w = 0;
    if (w == about_w) about_w = 0;
    if (w == set_w) set_w = 0;
    if (w == cal_w) cal_w = 0;
}
