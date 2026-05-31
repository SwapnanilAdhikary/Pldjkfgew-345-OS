#include "gfx.h"
#include "font8x8.h"
#include "pmm.h"
#include <stdint.h>
#include <stdbool.h>

#define PAGE_SIZE 4096

#define VGA_FB_8     ((volatile uint8_t *)0xA0000)
#define VBE_DISPI_IO 0x01CE

int gfx_screen_w = 1920;
int gfx_screen_h = 1080;
int gfx_pitch = 1920;
int gfx_font_scale = 3;

static volatile uint32_t *vbe_lfb;
static volatile uint32_t *vbe_front;
static volatile uint32_t *vbe_back;
static bool use_dblbuf;
static bool graphics_mode;
static bool use_vbe;

static const uint32_t palette[16] = {
    0x000000, 0x0000AA, 0x00AA00, 0x00AAAA,
    0xAA0000, 0xAA00AA, 0xAA5500, 0xAAAAAA,
    0x555555, 0x5555FF, 0x55FF55, 0x55FFFF,
    0xFF5555, 0xFF55FF, 0xFFFF55, 0xFFFFFF
};

static inline uint32_t color_rgb(uint8_t c) {
    uint32_t rgb = palette[c & 15];
    return use_vbe ? (0xFF000000u | rgb) : rgb;
}

static void fill32(volatile uint32_t *dst, uint32_t rgb, uint32_t count) {
    __asm__ volatile(
        "cld\n"
        "rep stosl"
        : "+D"(dst), "+c"(count)
        : "a"(rgb)
        : "memory");
}

static void blit32(volatile uint32_t *dst, const volatile uint32_t *src,
                   uint32_t count) {
    const uint32_t *s = (const uint32_t *)src;
    uint32_t *d = (uint32_t *)dst;
    for (uint32_t i = 0; i < count; i++)
        d[i] = s[i];
}

static volatile uint32_t *alloc_back_buffer(uint32_t pixels) {
    uint32_t pages = (pixels * 4u + PAGE_SIZE - 1u) / PAGE_SIZE;
    void *base = 0;
    for (uint32_t i = 0; i < pages; i++) {
        void *pg = pmm_alloc_page();
        if (!pg) {
            if (base) {
                for (uint32_t j = 0; j < i; j++)
                    pmm_free_page((void *)((uintptr_t)base + j * PAGE_SIZE));
            }
            return 0;
        }
        if (!base)
            base = pg;
    }
    return (volatile uint32_t *)base;
}

static inline void outb(uint16_t port, uint8_t val) {
    __asm__ volatile("outb %0, %1" : : "a"(val), "Nd"(port));
}
static inline uint8_t inb(uint16_t port) {
    uint8_t r;
    __asm__ volatile("inb %1, %0" : "=a"(r) : "Nd"(port));
    return r;
}

static void wait_vsync(void) {
    while (inb(0x3DA) & 0x08) { }
    while (!(inb(0x3DA) & 0x08)) { }
}

static inline void outw(uint16_t port, uint16_t val) {
    __asm__ volatile("outw %0, %1" : : "a"(val), "Nd"(port));
}
static inline uint16_t inw(uint16_t port) {
    uint16_t r;
    __asm__ volatile("inw %1, %0" : "=a"(r) : "Nd"(port));
    return r;
}
static inline uint32_t inl(uint16_t port) {
    uint32_t r;
    __asm__ volatile("inl %1, %0" : "=a"(r) : "Nd"(port));
    return r;
}
static inline void outl(uint16_t port, uint32_t val) {
    __asm__ volatile("outl %0, %1" : : "a"(val), "Nd"(port));
}

static uint32_t pci_cfg_read32(uint8_t bus, uint8_t dev, uint8_t fn, uint8_t off) {
    uint32_t addr = 0x80000000u
        | ((uint32_t)bus << 16)
        | ((uint32_t)dev << 11)
        | ((uint32_t)fn << 8)
        | (off & 0xFCu);
    outl(0xCF8, addr);
    return inl(0xCFC);
}

/* QEMU maps std-VGA VRAM at PCI BAR0 (not legacy 0xE0000000). */
static volatile uint32_t *vga_framebuffer_phys(void) {
    for (uint8_t dev = 0; dev < 32; dev++) {
        uint32_t id = pci_cfg_read32(0, dev, 0, 0x00);
        if (id == 0xFFFFFFFFu)
            continue;
        uint32_t class = pci_cfg_read32(0, dev, 0, 0x08) >> 16;
        if (class != 0x0300u)
            continue;
        uint32_t bar0 = pci_cfg_read32(0, dev, 0, 0x10);
        if (bar0 & 1u)
            continue;
        return (volatile uint32_t *)(uintptr_t)(bar0 & 0xFFFFFFF0u);
    }
    return (volatile uint32_t *)(uintptr_t)0xE0000000u;
}

/* QEMU std-VGA BAR2 +0x604: force little-endian 32bpp (Bochs QEXT byteorder). */
static void vga_set_little_endian_fb(void) {
    for (uint8_t dev = 0; dev < 32; dev++) {
        if ((pci_cfg_read32(0, dev, 0, 0x08) >> 16) != 0x0300u)
            continue;
        uint32_t bar2 = pci_cfg_read32(0, dev, 0, 0x18) & 0xFFFFFFF0u;
        if (!bar2)
            return;
        volatile uint32_t *order =
            (volatile uint32_t *)(uintptr_t)(bar2 + 0x604u);
        if (*order != 0x1e1e1e1eu)
            *order = 0x1e1e1e1eu;
        return;
    }
}

static void vbe_write(uint16_t idx, uint16_t val) {
    outw(VBE_DISPI_IO, idx);
    outw(VBE_DISPI_IO + 1, val);
}

static uint16_t vbe_read(uint16_t idx) {
    outw(VBE_DISPI_IO, idx);
    return inw(VBE_DISPI_IO + 1);
}

static bool gfx_set_mode_vbe_1080p(void) {
    if (vbe_read(0) != 0xB0C5)
        return false;

    vbe_write(4, 0);
    vbe_write(1, 1920);
    vbe_write(2, 1080);
    vbe_write(3, 32);
    vbe_write(6, 1920);
    vbe_write(7, 1080);
    vbe_write(4, 0x41);

    if (vbe_read(1) != 1920 || vbe_read(2) != 1080)
        return false;
    if ((vbe_read(4) & 0x41) != 0x41)
        return false;

    gfx_pitch = (int)vbe_read(6);
    if (gfx_pitch < 1920)
        gfx_pitch = 1920;

    vga_set_little_endian_fb();
    vbe_front = vga_framebuffer_phys();
    uint32_t pixels = (uint32_t)gfx_pitch * (uint32_t)gfx_screen_h;
    vbe_back = alloc_back_buffer(pixels);
    if (vbe_back) {
        vbe_lfb = vbe_back;
        use_dblbuf = true;
    } else {
        vbe_lfb = vbe_front;
        use_dblbuf = false;
    }

    gfx_screen_w = 1920;
    gfx_screen_h = 1080;
    gfx_font_scale = 3;
    use_vbe = true;
    graphics_mode = true;
    return true;
}

static void vga_write_seq(uint8_t idx, uint8_t data) {
    outb(0x3C4, idx);
    outb(0x3C5, data);
}
static void vga_write_crtc(uint8_t idx, uint8_t data) {
    outb(0x3D4, idx);
    outb(0x3D5, data);
}
static void vga_write_gc(uint8_t idx, uint8_t data) {
    outb(0x3CE, idx);
    outb(0x3CF, data);
}
static void vga_write_attr(uint8_t idx, uint8_t data) {
    (void)inb(0x3DA);
    outb(0x3C0, idx);
    outb(0x3C0, data);
}

static void dac_set_std_palette(void) {
    static const uint8_t pal[16][3] = {
        {0,0,0},{0,0,42},{0,42,0},{0,42,42},{42,0,0},{42,0,42},
        {42,21,0},{42,42,42},{21,21,21},{21,21,63},{21,63,21},
        {21,63,63},{63,21,21},{63,21,63},{63,63,21},{63,63,63}
    };
    outb(0x3C8, 0);
    for (int i = 0; i < 16; i++) {
        outb(0x3C9, pal[i][0]);
        outb(0x3C9, pal[i][1]);
        outb(0x3C9, pal[i][2]);
    }
}

static void gfx_set_mode_13h(void) {
    __asm__ volatile("cli");
    vbe_write(4, 0);
    outb(0x3C2, 0xE3);
    vga_write_seq(0x00, 0x03);
    vga_write_seq(0x01, 0x01);
    vga_write_seq(0x02, 0x0F);
    vga_write_seq(0x03, 0x00);
    vga_write_seq(0x04, 0x0E);
    outb(0x3D4, 0x11);
    vga_write_crtc(0x11, (uint8_t)(inb(0x3D5) & ~0x80));
    vga_write_crtc(0x00, 0x5F);
    vga_write_crtc(0x01, 0x4F);
    vga_write_crtc(0x02, 0x50);
    vga_write_crtc(0x03, 0x82);
    vga_write_crtc(0x04, 0x54);
    vga_write_crtc(0x05, 0x80);
    vga_write_crtc(0x06, 0x0B);
    vga_write_crtc(0x07, 0x3E);
    vga_write_crtc(0x08, 0x00);
    vga_write_crtc(0x09, 0x40);
    vga_write_crtc(0x10, 0xEA);
    vga_write_crtc(0x11, 0x8C);
    vga_write_crtc(0x12, 0xDF);
    vga_write_crtc(0x13, 0x28);
    vga_write_crtc(0x14, 0x00);
    vga_write_crtc(0x15, 0xE7);
    vga_write_crtc(0x16, 0x04);
    vga_write_crtc(0x17, 0xE3);
    vga_write_gc(0x00, 0x00);
    vga_write_gc(0x01, 0x00);
    vga_write_gc(0x02, 0x00);
    vga_write_gc(0x03, 0x00);
    vga_write_gc(0x04, 0x00);
    vga_write_gc(0x05, 0x40);
    vga_write_gc(0x06, 0x05);
    vga_write_gc(0x07, 0x0F);
    vga_write_gc(0x08, 0xFF);
    for (int i = 0; i < 16; i++)
        vga_write_attr((uint8_t)i, (uint8_t)i);
    vga_write_attr(0x10, 0x41);
    vga_write_attr(0x11, 0x00);
    vga_write_attr(0x12, 0x0F);
    vga_write_attr(0x13, 0x00);
    vga_write_attr(0x14, 0x00);
    (void)inb(0x3DA);
    outb(0x3C0, 0x20);
    dac_set_std_palette();
    gfx_screen_w = 320;
    gfx_screen_h = 200;
    gfx_pitch = 320;
    gfx_font_scale = 2;
    use_vbe = false;
    use_dblbuf = false;
    vbe_lfb = 0;
    vbe_front = 0;
    vbe_back = 0;
    graphics_mode = true;
    __asm__ volatile("sti");
}

void gfx_set_mode_text(void) {
    __asm__ volatile("cli");
    if (use_vbe)
        vbe_write(4, 0);
    outb(0x3C2, 0x67);
    vga_write_seq(0x00, 0x03);
    vga_write_seq(0x01, 0x00);
    vga_write_seq(0x02, 0x03);
    vga_write_seq(0x03, 0x00);
    vga_write_seq(0x04, 0x02);
    vga_write_crtc(0x11, 0x0B);
    graphics_mode = false;
    use_vbe = false;
    __asm__ volatile("sti");
}

bool gfx_is_graphics(void) { return graphics_mode; }
bool gfx_is_1080p(void) { return use_vbe && gfx_screen_w >= 1920; }

void gfx_init(void) {
    graphics_mode = false;
    use_vbe = false;
    use_dblbuf = false;
    vbe_lfb = 0;
    vbe_front = 0;
    vbe_back = 0;
    if (!gfx_set_mode_vbe_1080p())
        gfx_set_mode_13h();
    gfx_clear(1);
    gfx_present();
}

void gfx_present(void) {
    if (!use_vbe || !use_dblbuf || !vbe_front || !vbe_back)
        return;
    wait_vsync();
    blit32(vbe_front, vbe_back, (uint32_t)(gfx_pitch * gfx_screen_h));
}

static inline uint32_t fb_pixel(uint32_t rgb) {
    return 0xFF000000u | (rgb & 0xFFFFFFu);
}

static inline void fb_put_rgb(int x, int y, uint32_t rgb) {
    if (x < 0 || y < 0 || x >= gfx_screen_w || y >= gfx_screen_h) return;
    if (use_vbe)
        vbe_lfb[y * gfx_pitch + x] = fb_pixel(rgb);
    else
        VGA_FB_8[y * 320 + x] = (uint8_t)(rgb & 15);
}

void gfx_put_pixel(int x, int y, uint8_t c) {
    fb_put_rgb(x, y, color_rgb(c));
}

uint8_t gfx_get_pixel(int x, int y) {
    if (x < 0 || y < 0 || x >= gfx_screen_w || y >= gfx_screen_h) return 0;
    if (use_vbe) {
        uint32_t rgb = vbe_lfb[y * gfx_pitch + x] & 0xFFFFFFu;
        for (int i = 0; i < 16; i++)
            if (palette[i] == rgb) return (uint8_t)i;
        return 0;
    }
    return VGA_FB_8[y * 320 + x];
}

void gfx_read_rect32(int x, int y, int w, int h, uint32_t *out) {
    if (!out || w <= 0 || h <= 0 || !use_vbe) return;
    for (int j = 0; j < h; j++) {
        int py = y + j;
        if (py < 0 || py >= gfx_screen_h) continue;
        for (int i = 0; i < w; i++) {
            int px = x + i;
            if (px < 0 || px >= gfx_screen_w) {
                out[j * w + i] = 0;
                continue;
            }
            out[j * w + i] = vbe_lfb[py * gfx_pitch + px];
        }
    }
}

void gfx_write_rect32(int x, int y, int w, int h, const uint32_t *src) {
    if (!src || w <= 0 || h <= 0 || !use_vbe) return;
    for (int j = 0; j < h; j++) {
        int py = y + j;
        if (py < 0 || py >= gfx_screen_h) continue;
        for (int i = 0; i < w; i++) {
            int px = x + i;
            if (px < 0 || px >= gfx_screen_w) continue;
            vbe_lfb[py * gfx_pitch + px] = src[j * w + i];
        }
    }
}

void gfx_clear(uint8_t c) {
    uint32_t rgb = color_rgb(c);
    if (use_vbe) {
        uint32_t px = fb_pixel(rgb);
        for (int y = 0; y < gfx_screen_h; y++)
            fill32(vbe_lfb + y * gfx_pitch, px, (uint32_t)gfx_screen_w);
        return;
    }
    for (int i = 0; i < 320 * 200; i++)
        VGA_FB_8[i] = c;
}

void gfx_fill_rect(int x, int y, int w, int h, uint8_t c) {
    if (w <= 0 || h <= 0) return;
    if (x < 0) { w += x; x = 0; }
    if (y < 0) { h += y; y = 0; }
    if (x + w > gfx_screen_w) w = gfx_screen_w - x;
    if (y + h > gfx_screen_h) h = gfx_screen_h - y;
    if (w <= 0 || h <= 0) return;

    uint32_t rgb = color_rgb(c);
    if (use_vbe) {
        uint32_t px = fb_pixel(rgb);
        for (int j = 0; j < h; j++)
            fill32(vbe_lfb + y * gfx_pitch + x + j * gfx_pitch, px, (uint32_t)w);
        return;
    }
    for (int j = 0; j < h; j++)
        for (int i = 0; i < w; i++)
            VGA_FB_8[(y + j) * 320 + x + i] = c;
}

void gfx_draw_rect(int x, int y, int w, int h, uint8_t c) {
    gfx_draw_line(x, y, x + w - 1, y, c);
    gfx_draw_line(x, y + h - 1, x + w - 1, y + h - 1, c);
    gfx_draw_line(x, y, x, y + h - 1, c);
    gfx_draw_line(x + w - 1, y, x + w - 1, y + h - 1, c);
}

void gfx_draw_line(int x0, int y0, int x1, int y1, uint8_t c) {
    uint32_t rgb = color_rgb(c);
    int dx = x1 - x0, dy = y1 - y0;
    int sx = dx < 0 ? -1 : 1, sy = dy < 0 ? -1 : 1;
    if (dx < 0) dx = -dx;
    if (dy < 0) dy = -dy;
    int err = dx - dy;
    for (;;) {
        fb_put_rgb(x0, y0, rgb);
        if (x0 == x1 && y0 == y1) break;
        int e2 = 2 * err;
        if (e2 > -dy) { err -= dy; x0 += sx; }
        if (e2 < dx)  { err += dx; y0 += sy; }
    }
}

void gfx_blit(int dx, int dy, int w, int h, const uint8_t *src) {
    for (int j = 0; j < h; j++)
        for (int i = 0; i < w; i++)
            gfx_put_pixel(dx + i, dy + j, src[j * w + i]);
}

void gfx_blit_rgba_scaled(int dx, int dy, int w, int h, const uint32_t *rgba, int scale) {
    if (!rgba || scale < 1 || !use_vbe) return;
    for (int j = 0; j < h; j++) {
        int py = dy + j * scale;
        if (py < 0 || py >= gfx_screen_h) continue;
        for (int i = 0; i < w; i++) {
            uint32_t p = rgba[j * w + i];
            uint8_t a = (uint8_t)(p >> 24);
            if (a < 16) continue;
            uint32_t rgb = 0xFF000000u | (p & 0xFFFFFFu);
            if ((p & 0xFFFFFFu) == 0xFF00FFu) continue;
            int px = dx + i * scale;
            if (px < 0 || px + scale > gfx_screen_w) continue;
            if (scale == 1) {
                vbe_lfb[py * gfx_pitch + px] = rgb;
            } else {
                for (int sy = 0; sy < scale; sy++)
                    fill32(vbe_lfb + (py + sy) * gfx_pitch + px, rgb, (uint32_t)scale);
            }
        }
    }
}

void gfx_draw_char(int x, int y, char ch, uint8_t fg, uint8_t bg) {
    if (ch < 32 || ch > 126) ch = '?';
    const uint8_t *glyph = font8x8_basic[(unsigned char)ch - 32];
    uint32_t fr = color_rgb(fg), br = color_rgb(bg);
    int s = gfx_font_scale;
    for (int row = 0; row < 8; row++) {
        uint8_t bits = glyph[row];
        for (int col = 0; col < 8; col++) {
            uint32_t rgb = (bits & (0x80 >> col)) ? fr : br;
            /* QEMU Bochs LFB scans glyphs right-to-left; mirror columns. */
            int tx = use_vbe ? x + (7 - col) * s : x + col * s;
            for (int dy = 0; dy < s; dy++)
                for (int dx = 0; dx < s; dx++)
                    fb_put_rgb(tx + dx, y + row * s + dy, rgb);
        }
    }
}

void gfx_draw_string(int x, int y, const char *s, uint8_t fg, uint8_t bg) {
    int cx = x;
    int adv = 8 * gfx_font_scale;
    while (s && *s) {
        gfx_draw_char(cx, y, *s++, fg, bg);
        cx += adv;
        if (cx >= gfx_screen_w) break;
    }
}

#define GCON_MAX_COLS 240
#define GCON_MAX_ROWS 48

static int gcon_x, gcon_y, gcon_w, gcon_h;
static int gcon_col, gcon_row;
static int gcon_buf_cols, gcon_buf_rows;
static uint8_t gcon_fg = 15, gcon_bg = 7;
static char gcon_cells[GCON_MAX_ROWS][GCON_MAX_COLS];
static uint8_t gcon_fg_cells[GCON_MAX_ROWS][GCON_MAX_COLS];
static uint8_t gcon_bg_cells[GCON_MAX_ROWS][GCON_MAX_COLS];

static int gcon_cell(void) { return 8 * gfx_font_scale; }

static void gcon_store(int row, int col, char c) {
    if (row < 0 || col < 0 || row >= gcon_buf_rows || col >= gcon_buf_cols)
        return;
    gcon_cells[row][col] = c;
    gcon_fg_cells[row][col] = gcon_fg;
    gcon_bg_cells[row][col] = gcon_bg;
}

void gcon_init(int x, int y, int w, int h) {
    gcon_x = x; gcon_y = y; gcon_w = w; gcon_h = h;
    gcon_col = gcon_row = 0;
    int cell = gcon_cell();
    gcon_buf_cols = w / cell;
    gcon_buf_rows = h / cell;
    if (gcon_buf_cols > GCON_MAX_COLS) gcon_buf_cols = GCON_MAX_COLS;
    if (gcon_buf_rows > GCON_MAX_ROWS) gcon_buf_rows = GCON_MAX_ROWS;
    if (gcon_buf_cols < 1) gcon_buf_cols = 1;
    if (gcon_buf_rows < 1) gcon_buf_rows = 1;
    for (int r = 0; r < gcon_buf_rows; r++)
        for (int c = 0; c < gcon_buf_cols; c++) {
            gcon_cells[r][c] = ' ';
            gcon_fg_cells[r][c] = gcon_fg;
            gcon_bg_cells[r][c] = gcon_bg;
        }
}

void gcon_bind(int x, int y, int w, int h) {
    if (x == gcon_x && y == gcon_y && w == gcon_w && h == gcon_h)
        return;
    gcon_init(x, y, w, h);
}

void gcon_redraw(void) {
    int cell = gcon_cell();
    for (int r = 0; r < gcon_buf_rows; r++)
        for (int c = 0; c < gcon_buf_cols; c++)
            gfx_draw_char(gcon_x + c * cell, gcon_y + r * cell,
                          gcon_cells[r][c], gcon_fg_cells[r][c],
                          gcon_bg_cells[r][c]);
}

void gcon_clear(void) {
    for (int r = 0; r < gcon_buf_rows; r++)
        for (int c = 0; c < gcon_buf_cols; c++) {
            gcon_cells[r][c] = ' ';
            gcon_fg_cells[r][c] = gcon_fg;
            gcon_bg_cells[r][c] = gcon_bg;
        }
    gfx_fill_rect(gcon_x, gcon_y, gcon_w, gcon_h, gcon_bg);
    gcon_col = gcon_row = 0;
}

void gcon_set_color(uint8_t fg, uint8_t bg) {
    gcon_fg = fg;
    gcon_bg = bg;
}

static void gcon_scroll(void) {
    if (gcon_row < gcon_buf_rows - 1) return;
    for (int r = 0; r < gcon_buf_rows - 1; r++)
        for (int c = 0; c < gcon_buf_cols; c++) {
            gcon_cells[r][c] = gcon_cells[r + 1][c];
            gcon_fg_cells[r][c] = gcon_fg_cells[r + 1][c];
            gcon_bg_cells[r][c] = gcon_bg_cells[r + 1][c];
        }
    for (int c = 0; c < gcon_buf_cols; c++) {
        gcon_cells[gcon_buf_rows - 1][c] = ' ';
        gcon_fg_cells[gcon_buf_rows - 1][c] = gcon_fg;
        gcon_bg_cells[gcon_buf_rows - 1][c] = gcon_bg;
    }
    gcon_row = gcon_buf_rows - 1;
}

void gcon_putchar(char c) {
    int cell = gcon_cell();
    int cols = gcon_w / cell;
    if (cols < 1) cols = 1;
    if (c == '\n') {
        gcon_col = 0;
        gcon_row++;
        if (gcon_row >= gcon_buf_rows) gcon_scroll();
        return;
    }
    if (c == '\b') {
        if (gcon_col) {
            gcon_col--;
            gcon_store(gcon_row, gcon_col, ' ');
            gfx_fill_rect(gcon_x + gcon_col * cell, gcon_y + gcon_row * cell,
                          cell, cell, gcon_bg);
        }
        return;
    }
    gcon_store(gcon_row, gcon_col, c);
    gfx_draw_char(gcon_x + gcon_col * cell, gcon_y + gcon_row * cell,
                  c, gcon_fg, gcon_bg);
    gcon_col++;
    if (gcon_col >= cols) {
        gcon_col = 0;
        gcon_row++;
        if (gcon_row >= gcon_buf_rows) gcon_scroll();
    }
}

void gcon_puts(const char *s) {
    while (s && *s) gcon_putchar(*s++);
}

void gcon_get_cursor(int *row, int *col) {
    if (row) *row = gcon_row;
    if (col) *col = gcon_col;
}
