#ifndef PIT_H
#define PIT_H

#include <stdint.h>

void pit_init(uint32_t hz);
void pit_on_tick(void);
uint32_t pit_ticks(void);
void sleep_ms(uint32_t ms);

#endif
