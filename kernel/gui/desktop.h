#ifndef DESKTOP_H
#define DESKTOP_H

#include "wm.h"

void desktop_run(void);
void desktop_on_window_closed(window_t *w);
bool gui_terminal_focused(void);
uint8_t desktop_bg_color(void);
bool desktop_sound_enabled(void);
void desktop_set_sound(bool on);
void desktop_cycle_bg(void);

void terminal_open(void);
void desktop_open_cube(void);
void desktop_open_maze(void);

extern window_t *desktop_term_window;

#endif
