#include "keyboard.h"
#include "vga.h"
#include "gfx.h"

static char line[128];
static size_t line_len;
static bool line_ready;
static bool ext_sc; /* 0xE0 prefix (scancode set 1) */
static void (*key_hook)(char c, uint8_t sc);
static bool (*term_focus_fn)(void);

static inline uint8_t inb(uint16_t port) {
    uint8_t r;
    __asm__ volatile("inb %1, %0" : "=a"(r) : "Nd"(port));
    return r;
}

static inline void outb(uint16_t port, uint8_t val) {
    __asm__ volatile("outb %0, %1" : : "a"(val), "Nd"(port));
}

static const char sc_ascii[] = {
    0, 27, '1','2','3','4','5','6','7','8','9','0','-','=','\b',
    '\t','q','w','e','r','t','y','u','i','o','p','[',']','\n', 0,
    'a','s','d','f','g','h','j','k','l',';','\'','`', 0,'\\',
    'z','x','c','v','b','n','m',',','.','/', 0, '*', 0, ' '
};

static void keyboard_flush(void) {
    while (inb(0x64) & 1)
        (void)inb(0x60);
    ext_sc = false;
}

void keyboard_init(void) {
    line_len = 0;
    line_ready = false;
    line[0] = 0;
    ext_sc = false;

    /* QEMU's i8042 powers up with the keyboard already scanning (set 2)
     * and controller translation enabled (config bit 6), so we deliberately
     * do NOT reset the device or toggle scanning -- that dance is what was
     * leaving the keyboard silent. We only ensure port 1 is enabled, its
     * clock is on, IRQ1 is delivered, and translation stays on, then drain
     * any bytes that arrived during boot. */
    keyboard_flush();                          /* drain stale scancodes */
}

void keyboard_set_hook(void (*fn)(char c, uint8_t sc)) {
    key_hook = fn;
}

void keyboard_set_term_focus(bool (*fn)(void)) {
    term_focus_fn = fn;
}

static bool term_accepts_line(void) {
    if (!gfx_is_graphics()) return true;
    return term_focus_fn ? term_focus_fn() : true;
}

static void echo_char(char c) {
    if (gfx_is_graphics()) {
        if (term_accepts_line()) gcon_putchar(c);
        return;
    }
    if (c == '\b') {
        size_t r, col;
        vga_get_cursor(&r, &col);
        if (col) {
            vga_set_cursor(r, col - 1);
            vga_putchar(' ');
            vga_set_cursor(r, col - 1);
        }
        return;
    }
    if (c == '\n') {
        vga_putchar('\n');
        return;
    }
    if (c >= 32 && c < 127)
        vga_putchar(c);
}

static void append_char(char c) {
    if (!term_accepts_line()) return;
    if (c == '\n') {
        line[line_len] = 0;
        line_ready = true;
        echo_char('\n');
        return;
    }
    if (c == '\b') {
        if (line_len) {
            line[--line_len] = 0;
            echo_char('\b');
        }
        return;
    }
    if (line_len < sizeof(line) - 2) {
        line[line_len++] = c;
        line[line_len] = 0;
        echo_char(c);
    }
}

static void keyboard_process(uint8_t sc) {
    if (sc == 0xE0) {
        ext_sc = true;
        return;
    }
    if (sc & 0x80) {
        ext_sc = false;
        return;
    }
    /* Keypad Enter: E0 1C */
    if (ext_sc && sc == 0x1C) {
        ext_sc = false;
        append_char('\n');
        return;
    }
    ext_sc = false;

    if (sc == 0x01) {
        if (key_hook) key_hook(27, sc);
        return;
    }
    /* Arrow keys only — space (0x39) must fall through to sc_ascii + append_char */
    if (sc == 0x48 || sc == 0x50 || sc == 0x4B || sc == 0x4D) {
        if (key_hook) key_hook(0, sc);
        return;
    }
    if (sc >= sizeof(sc_ascii))
        return;
    char c = sc_ascii[sc];
    if (!c)
        return;
    if (key_hook) key_hook(c, sc);
    if (!term_accepts_line()) return;
    append_char(c);
}

/* Drain every byte currently in the 8042 output buffer, processing each
 * scancode exactly once. Port 0x60 is only read while the output-buffer-full
 * status bit (0x64 bit 0) is set; reading it while empty returns a stale byte.
 * This is the sole reader of 0x60 and runs in IRQ context (interrupts
 * disabled), so it cannot race with itself or be re-entered mid-read. */
void keyboard_poll(void) {
    while (inb(0x64) & 1) {
        uint8_t sc = inb(0x60);
        keyboard_process(sc);
    }
}

void keyboard_on_irq(void) {
    keyboard_poll();
}

bool keyboard_has_line(void) { return line_ready; }

size_t keyboard_read_line(char *buf, size_t max) {
    if (!line_ready) return 0;
    size_t i = 0;
    while (line[i] && i < max - 1) {
        buf[i] = line[i];
        i++;
    }
    buf[i] = 0;
    line_ready = false;
    line_len = 0;
    line[0] = 0;
    return i;
}
