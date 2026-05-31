#include "vga.h"
#include <stdarg.h>
#include <stdint.h>

static uint16_t *const VGA_BUF = (uint16_t *)0xB8000;
static const size_t VGA_W = 80;
static const size_t VGA_ROWS = 25;

static size_t row, col;
static uint8_t color;

static inline void outb(uint16_t port, uint8_t val) {
    __asm__ volatile("outb %0, %1" : : "a"(val), "Nd"(port));
}

static inline uint8_t vga_entry_color(enum vga_color fg, enum vga_color bg) {
    return (uint8_t)(fg | (bg << 4));
}

static inline uint16_t vga_entry(unsigned char c, uint8_t clr) {
    return (uint16_t)c | ((uint16_t)clr << 8);
}

void vga_init(void) {
    row = col = 0;
    color = vga_entry_color(VGA_LIGHT_GREY, VGA_BLACK);
    vga_clear();
}

void vga_set_color(uint8_t fg, uint8_t bg) {
    color = vga_entry_color((enum vga_color)fg, (enum vga_color)bg);
}

void vga_clear(void) {
    for (size_t y = 0; y < VGA_ROWS; y++)
        for (size_t x = 0; x < VGA_W; x++)
            VGA_BUF[y * VGA_W + x] = vga_entry(' ', color);
    row = col = 0;
    vga_set_cursor(0, 0);
}

void vga_set_cursor(size_t r, size_t c) {
    row = r;
    col = c;
    uint16_t pos = (uint16_t)(r * VGA_W + c);
    outb(0x3D4, 0x0F);
    outb(0x3D5, (uint8_t)(pos & 0xFF));
    outb(0x3D4, 0x0E);
    outb(0x3D5, (uint8_t)((pos >> 8) & 0xFF));
}

void vga_get_cursor(size_t *r, size_t *c) {
    if (r) *r = row;
    if (c) *c = col;
}

void vga_scroll(void) {
    for (size_t y = 1; y < VGA_ROWS; y++)
        for (size_t x = 0; x < VGA_W; x++)
            VGA_BUF[(y - 1) * VGA_W + x] = VGA_BUF[y * VGA_W + x];
    for (size_t x = 0; x < VGA_W; x++)
        VGA_BUF[(VGA_ROWS - 1) * VGA_W + x] = vga_entry(' ', color);
    if (row) row--;
    vga_set_cursor(row, col);
}

void vga_putchar(char ch) {
    if (ch == '\n') {
        col = 0;
        if (++row >= VGA_ROWS) {
            vga_scroll();
            row = VGA_ROWS - 1;
        }
        vga_set_cursor(row, col);
        return;
    }
    VGA_BUF[row * VGA_W + col] = vga_entry((unsigned char)ch, color);
    if (++col >= VGA_W) {
        col = 0;
        if (++row >= VGA_ROWS) {
            vga_scroll();
            row = VGA_ROWS - 1;
        }
    }
    vga_set_cursor(row, col);
}

void vga_puts(const char *s) {
    while (s && *s) vga_putchar(*s++);
}

static void print_uint(uint32_t v, int base) {
    char buf[12];
    int i = 0;
    if (!v) { vga_putchar('0'); return; }
    while (v) {
        int d = v % base;
        buf[i++] = (char)(d < 10 ? '0' + d : 'a' + d - 10);
        v /= base;
    }
    while (i) vga_putchar(buf[--i]);
}

void printk(const char *fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    for (; *fmt; fmt++) {
        if (*fmt != '%') { vga_putchar(*fmt); continue; }
        fmt++;
        switch (*fmt) {
        case 's': vga_puts(va_arg(ap, const char *)); break;
        case 'c': vga_putchar((char)va_arg(ap, int)); break;
        case 'd': print_uint(va_arg(ap, uint32_t), 10); break;
        case 'x': print_uint(va_arg(ap, uint32_t), 16); break;
        case '%': vga_putchar('%'); break;
        default: vga_putchar(*fmt); break;
        }
    }
    va_end(ap);
}
