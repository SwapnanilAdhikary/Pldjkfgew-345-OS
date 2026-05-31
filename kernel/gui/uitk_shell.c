#include "uitk_shell.h"
#include "gfx.h"

void uitk_bevel_out(int x, int y, int w, int h) {
    gfx_fill_rect(x, y, w, h, 7);
    gfx_draw_line(x, y, x + w - 1, y, 15);
    gfx_draw_line(x, y, x, y + h - 1, 15);
    gfx_draw_line(x, y + h - 1, x + w - 1, y + h - 1, 8);
    gfx_draw_line(x + w - 1, y, x + w - 1, y + h - 1, 8);
}

void uitk_bevel_in(int x, int y, int w, int h) {
    gfx_fill_rect(x, y, w, h, 7);
    gfx_draw_line(x, y, x + w - 1, y, 8);
    gfx_draw_line(x, y, x, y + h - 1, 8);
    gfx_draw_line(x, y + h - 1, x + w - 1, y + h - 1, 15);
    gfx_draw_line(x + w - 1, y, x + w - 1, y + h - 1, 15);
}

void uitk_icon_folder(int x, int y, int s, bool sel) {
    uint8_t body = sel ? 0 : 14;
    uint8_t tab = sel ? 8 : 11;
    int w = s, h = s;
    if (sel) gfx_fill_rect(x - 2, y - 2, w + 4, h + 4, 0);
    gfx_fill_rect(x, y + h / 4, w, h - h / 4, body);
    gfx_fill_rect(x, y, w / 2, h / 3, tab);
    gfx_draw_rect(x, y, w, h, sel ? 15 : 8);
}

void uitk_icon_exe(int x, int y, int s, bool sel) {
    if (sel) gfx_fill_rect(x - 2, y - 2, s + 4, s + 4, 0);
    gfx_fill_rect(x + 2, y + 2, s - 4, s - 4, sel ? 8 : 7);
    gfx_draw_rect(x + 2, y + 2, s - 4, s - 4, 15);
    gfx_fill_rect(x + s / 3, y + 4, s / 3, s / 3, sel ? 11 : 1);
    gfx_draw_string(x + 2, y + s - 10, "EXE", sel ? 15 : 0, sel ? 0 : 7);
}

void uitk_icon_drive(int x, int y, int s, const char *letter, bool sel) {
    if (sel) gfx_fill_rect(x - 2, y - 2, s + 4, s + 4, 0);
    gfx_fill_rect(x + 2, y + 4, s - 4, s - 6, sel ? 8 : 7);
    uitk_bevel_in(x + 2, y + 4, s - 4, s - 6);
    if (letter && *letter)
        gfx_draw_char(x + s / 2 - 4, y + s / 2 - 4, *letter, 0, 7);
}

void uitk_icon_trash(int x, int y, int s) {
    gfx_fill_rect(x + 4, y + 6, s - 8, s - 10, 8);
    gfx_fill_rect(x + 2, y + 4, s - 4, 4, 7);
    gfx_draw_line(x + 6, y + 2, x + s - 6, y + 2, 7);
}
