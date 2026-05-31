#include "pit.h"

static volatile uint32_t ticks;

static inline void outb(uint16_t port, uint8_t val) {
    __asm__ volatile("outb %0, %1" : : "a"(val), "Nd"(port));
}

void pit_init(uint32_t hz) {
    uint32_t divisor = 1193182 / hz;
    outb(0x43, 0x36);
    outb(0x40, (uint8_t)(divisor & 0xFF));
    outb(0x40, (uint8_t)((divisor >> 8) & 0xFF));
    ticks = 0;
}

void pit_on_tick(void) {
    ticks++;
}

uint32_t pit_ticks(void) { return ticks; }

void sleep_ms(uint32_t ms) {
    uint32_t end = ticks + (ms * 100) / 1000 + 1;
    while (ticks < end) __asm__ volatile("hlt");
}
