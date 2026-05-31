#include "mouse.h"
#include "gfx.h"
#include "isr.h"
#include <stdint.h>
#include <stdbool.h>

static int mx = 160, my = 100;
static uint8_t buttons;
static bool click_latch;
static uint8_t pkt[3];
static int pkt_idx;

#define CURSOR_COLS 7
#define CURSOR_ROWS 9
/* Max pointer footprint at GFX_SCALE == 4 */
#define CURSOR_MAX_W (CURSOR_COLS * 4)
#define CURSOR_MAX_H (CURSOR_ROWS * 4)

static int save_x, save_y, save_w, save_h;
static bool save_valid;
static uint32_t save_buf[CURSOR_MAX_W * CURSOR_MAX_H];

static inline void outb(uint16_t port, uint8_t val) {
    __asm__ volatile("outb %0, %1" : : "a"(val), "Nd"(port));
}
static inline uint8_t inb(uint16_t port) {
    uint8_t r;
    __asm__ volatile("inb %1, %0" : "=a"(r) : "Nd"(port));
    return r;
}

static void wait_write(void) {
    for (int i = 0; i < 100000; i++)
        if ((inb(0x64) & 2) == 0) return;
}

static uint8_t mouse_write(uint8_t cmd) {
    wait_write();
    outb(0x64, 0xD4);
    wait_write();
    outb(0x60, cmd);
    for (int i = 0; i < 100000; i++)
        if (inb(0x64) & 1) return inb(0x60);
    return 0;
}

static void pointer_bbox(int *ox, int *oy, int *ow, int *oh) {
    int s = GFX_SCALE;
    *ox = mx;
    *oy = my;
    *ow = CURSOR_COLS * s;
    *oh = CURSOR_ROWS * s;
    if (*ox + *ow > GFX_W) *ow = GFX_W - *ox;
    if (*oy + *oh > GFX_HEIGHT) *oh = GFX_HEIGHT - *oy;
    if (*ow < 0) *ow = 0;
    if (*oh < 0) *oh = 0;
}

void mouse_set_pos(int x, int y) {
    mx = x;
    my = y;
    if (mx < 0) mx = 0;
    if (my < 0) my = 0;
    if (mx >= GFX_W) mx = GFX_W - 1;
    if (my >= GFX_HEIGHT) my = GFX_HEIGHT - 1;
}

void mouse_init(void) {
    pkt_idx = 0;
    buttons = 0;
    click_latch = false;
    save_valid = false;
    wait_write();
    outb(0x64, 0xA8);
    wait_write();
    outb(0x64, 0x20);
    wait_write();
    uint8_t cfg = inb(0x60);
    cfg |= 0x02;
    cfg &= (uint8_t)~0x20;
    wait_write();
    outb(0x64, 0x60);
    wait_write();
    outb(0x60, cfg);
    mouse_write(0xF6);
    mouse_write(0xF4);
    irq_install_handler(12, 0);
}

static void process_packet(void) {
    if (!(pkt[0] & 0x08)) return;
    int dx = (int)(int8_t)pkt[1];
    int dy = (int)(int8_t)pkt[2];
    uint8_t new_btn = pkt[0] & 7;
    if ((new_btn & 1) && !(buttons & 1))
        click_latch = true;
    buttons = new_btn;
    mx += dx;
    my -= dy;
    if (mx < 0) mx = 0;
    if (my < 0) my = 0;
    if (mx >= GFX_W) mx = GFX_W - 1;
    if (my >= GFX_HEIGHT) my = GFX_HEIGHT - 1;
}

void mouse_on_irq(void) {
    while (inb(0x64) & 0x20) {
        uint8_t b = inb(0x60);
        pkt[pkt_idx++] = b;
        if (pkt_idx == 3) {
            process_packet();
            pkt_idx = 0;
        }
    }
}

void mouse_poll(void) { mouse_on_irq(); }

int mouse_x(void) { return mx; }
int mouse_y(void) { return my; }
uint8_t mouse_buttons(void) { return buttons; }
bool mouse_left_clicked(void) { return click_latch; }
bool mouse_left_down(void) { return buttons & 1; }
void mouse_consume_click(void) { click_latch = false; }

void mouse_pointer_forget(void) { save_valid = false; }

void mouse_pointer_erase(void) {
    if (!save_valid) return;
    gfx_write_rect32(save_x, save_y, save_w, save_h, save_buf);
    save_valid = false;
}

void mouse_pointer_draw(void) {
    static const char arrow[] =
        "X......"
        "XX....."
        "X.X...."
        "X..X..."
        "X...X.."
        "X....X."
        "X.....X"
        "XXXXXXX"
        ".......";

    pointer_bbox(&save_x, &save_y, &save_w, &save_h);
    if (save_w > 0 && save_h > 0) {
        gfx_read_rect32(save_x, save_y, save_w, save_h, save_buf);
        save_valid = true;
    } else {
        save_valid = false;
    }

    /* EGA bright rainbow: red, orange, yellow, green, cyan, blue, magenta, white */
    static const uint8_t rainbow[] = {12, 6, 14, 10, 11, 9, 13, 15};

    int s = GFX_SCALE;
    for (int y = 0; y < CURSOR_ROWS; y++)
        for (int x = 0; x < CURSOR_COLS; x++) {
            if (arrow[y * CURSOR_COLS + x] != 'X') continue;
            uint8_t c = rainbow[(x + y) % 8];
            for (int dy = 0; dy < s; dy++)
                for (int dx = 0; dx < s; dx++)
                    gfx_put_pixel(mx + x * s + dx, my + y * s + dy, c);
        }
}
