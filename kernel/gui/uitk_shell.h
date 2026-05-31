#ifndef UITK_SHELL_H
#define UITK_SHELL_H

#include <stdint.h>
#include <stdbool.h>

void uitk_bevel_out(int x, int y, int w, int h);
void uitk_bevel_in(int x, int y, int w, int h);
void uitk_icon_folder(int x, int y, int s, bool sel);
void uitk_icon_exe(int x, int y, int s, bool sel);
void uitk_icon_drive(int x, int y, int s, const char *letter, bool sel);
void uitk_icon_trash(int x, int y, int s);

#endif
