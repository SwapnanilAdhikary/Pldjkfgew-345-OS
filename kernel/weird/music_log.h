#ifndef MUSIC_LOG_H
#define MUSIC_LOG_H

#include <stdint.h>

void music_log_init(void);
void music_log_keypress(void);
void music_log_printk(int level);
void music_log_panic(void);
void music_log_boot_done(void);
void music_tone(uint16_t divisor, uint8_t ticks);

#endif
