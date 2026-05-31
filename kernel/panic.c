#include "panic.h"
#include "vga.h"
#include "weird/music_log.h"
#include <stdint.h>

void panic(const char *msg) {
    vga_set_color(4, 0);
    printk("PANIC: %s\n", msg);
    music_log_panic();
    for (;;) __asm__ volatile("hlt");
}
