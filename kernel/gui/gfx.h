#ifndef PLDJK_GFX_H
#define PLDJK_GFX_H

#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>

/* Set at runtime by gfx_init (1080p VBE or 320x200 fallback) */
extern int gfx_screen_w;
extern int gfx_screen_h;
extern int gfx_pitch;
extern int gfx_font_scale;

#define GFX_W       gfx_screen_w
#define GFX_HEIGHT  gfx_screen_h
#define GFX_SCALE   gfx_font_scale

void gfx_init(void);
void gfx_set_mode_text(void);
bool gfx_is_graphics(void);
bool gfx_is_1080p(void);
void gfx_present(void);

void gfx_put_pixel(int x, int y, uint8_t c);
uint8_t gfx_get_pixel(int x, int y);
void gfx_read_rect32(int x, int y, int w, int h, uint32_t *out);
void gfx_write_rect32(int x, int y, int w, int h, const uint32_t *src);
void gfx_clear(uint8_t c);
void gfx_fill_rect(int x, int y, int w, int h, uint8_t c);
void gfx_draw_rect(int x, int y, int w, int h, uint8_t c);
void gfx_draw_line(int x0, int y0, int x1, int y1, uint8_t c);
void gfx_blit(int dx, int dy, int w, int h, const uint8_t *src);
void gfx_blit_rgba_scaled(int dx, int dy, int w, int h, const uint32_t *rgba, int scale);

void gfx_draw_char(int x, int y, char ch, uint8_t fg, uint8_t bg);
void gfx_draw_string(int x, int y, const char *s, uint8_t fg, uint8_t bg);

void gcon_init(int x, int y, int w, int h);
void gcon_bind(int x, int y, int w, int h);
void gcon_clear(void);
void gcon_set_color(uint8_t fg, uint8_t bg);
void gcon_putchar(char c);
void gcon_puts(const char *s);
void gcon_redraw(void);
void gcon_get_cursor(int *row, int *col);

#endif /* PLDJK_GFX_H */
