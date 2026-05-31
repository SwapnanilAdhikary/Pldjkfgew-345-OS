#ifndef ICONS_H
#define ICONS_H
#include <stdint.h>
#include <stdbool.h>
#define ICON_TEX_W 32
#define ICON_TEX_H 32
typedef enum {
    ICON_CMD,
    ICON_CUBE,
    ICON_MAZE,
    ICON_PLASMA,
    ICON_STAR,
    ICON_MATRIX,
    ICON_FIRE,
    ICON_MANDEL,
    ICON_CLOCK,
    ICON_CALC,
    ICON_NOTE,
    ICON_FILES,
    ICON_SYSMON,
    ICON_PAINT,
    ICON_SNAKE,
    ICON_ABOUT,
    ICON_SETUP,
    ICON_CAL,
    ICON_ORACLE,
    ICON_BALL,
    ICON_DONUT,
    ICON_DVD,
    ICON_LIFE,
    ICON_TAROT,
    ICON_GLYPH,
    ICON_BOOTH,
    ICON_SCOPE,
    ICON_BELLS,
    ICON_GAMES,
    ICON_FOLDER,
    ICON_DRIVE,
    ICON_TRASH,
    ICON_COUNT
} icon_id_t;
const uint32_t *icon_pixels(icon_id_t id);
void icon_draw(int x, int y, int scale, icon_id_t id, bool selected);
#endif
