#include "console_io.h"
#include "gfx.h"
#include "vga.h"

void con_puts(const char *s) {
    if (gfx_is_graphics()) gcon_puts(s);
    else vga_puts(s);
}

void con_putchar(char c) {
    if (gfx_is_graphics()) gcon_putchar(c);
    else vga_putchar(c);
}

void con_set_color(uint8_t fg, uint8_t bg) {
    if (gfx_is_graphics()) gcon_set_color(fg, bg);
    else vga_set_color(fg, bg);
}
