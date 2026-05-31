#ifndef MOUSE_H
#define MOUSE_H

#include <stdint.h>
#include <stdbool.h>
#include "isr.h"

void mouse_init(void);
void mouse_set_pos(int x, int y);
void mouse_on_irq(void);
void mouse_poll(void);

int mouse_x(void);
int mouse_y(void);
uint8_t mouse_buttons(void);
bool mouse_left_clicked(void);
bool mouse_left_down(void);
void mouse_consume_click(void);
void mouse_pointer_forget(void);
void mouse_pointer_erase(void);
void mouse_pointer_draw(void);

#endif
