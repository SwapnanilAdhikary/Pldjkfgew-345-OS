#ifndef KEYBOARD_H
#define KEYBOARD_H

#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>

void keyboard_init(void);
void keyboard_on_irq(void);
void keyboard_poll(void);
void keyboard_set_hook(void (*fn)(char c, uint8_t sc));
void keyboard_set_term_focus(bool (*fn)(void));   /* fallback if IRQ path misses bytes */
bool keyboard_has_line(void);
size_t keyboard_read_line(char *buf, size_t max);

#endif
