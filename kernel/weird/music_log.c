#include "music_log.h"
#include "pit.h"

static inline void outb(uint16_t port, uint8_t val) {
    __asm__ volatile("outb %0, %1" : : "a"(val), "Nd"(port));
}
static inline uint8_t inb(uint16_t port) {
    uint8_t r;
    __asm__ volatile("inb %1, %0" : "=a"(r) : "Nd"(port));
    return r;
}

void music_tone(uint16_t divisor, uint8_t ticks) {
    if (!divisor) {
        uint8_t v = inb(0x61);
        outb(0x61, v & (uint8_t)~3);
        return;
    }
    outb(0x43, 0xB6);
    outb(0x42, (uint8_t)(divisor & 0xFF));
    outb(0x42, (uint8_t)(divisor >> 8));
    uint8_t v = inb(0x61);
    outb(0x61, v | 3);
    for (volatile int i = 0; i < ticks * 5000; i++) { }
    outb(0x61, v & (uint8_t)~3);
}

void music_log_init(void) {
    /* Silence PC speaker left on by MBR triptych */
    music_tone(0, 0);
}

void music_log_keypress(void) { /* optional: quiet click */ }
void music_log_printk(int level) {
    static const uint16_t tones[] = { 0x8000, 0x6000, 0x4000, 0x3000 };
    music_tone(tones[level & 3], 2);
}
void music_log_panic(void) {
    for (int i = 0; i < 6; i++) music_tone(0x2000 + i * 0x400, 4);
}
void music_log_boot_done(void) { music_tone(0x4CE0, 2); }
