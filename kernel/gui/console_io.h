#ifndef CONSOLE_IO_H
#define CONSOLE_IO_H

#include <stdint.h>

void con_puts(const char *s);
void con_putchar(char c);
void con_set_color(uint8_t fg, uint8_t bg);

#endif
