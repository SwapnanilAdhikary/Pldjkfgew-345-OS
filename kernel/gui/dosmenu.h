#ifndef DOSMENU_H
#define DOSMENU_H

#include <stdbool.h>

void dosmenu_paint(void);
bool dosmenu_handle_click(int mx, int my);
void dosmenu_set_hover(int mx, int my);

int dosmenu_menubar_height(void);
int dosmenu_sidebar_width(void);
int dosmenu_taskbar_height(void);
int dosmenu_client_bottom(void);
int dosmenu_header_height(void);
void dosmenu_get_client_rect(int *x, int *y, int *w, int *h);

#endif
