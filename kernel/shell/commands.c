#include "commands.h"
#include "console_io.h"
#include "haiku.h"
#include "sigilfs.h"
#include "weird/maze_fs.h"
#include "weird/cube_ps.h"
#include "gui/apps.h"
#include "gfx.h"
#include "desktop.h"
#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>

static int line_has(const char *line, const char *kw) {
    const char *p = line;
    while (*p) {
        const char *a = p, *b = kw;
        while (*a && *b && *a == *b) { a++; b++; }
        if (!*b) return 1;
        p++;
    }
    return 0;
}

static void cmd_help(void) {
    con_puts("Shell commands (keywords match any 5-7-5 line):\n");
    con_puts("help verse | runs now | syllables here | plasma storm\n");
    con_puts("clock time | calc | notepad notes | files browse\n");
    con_puts("sysmon monitor | paint draw | snake | about | settings\n");
    con_puts("oracle god | eight ball | donut | dvd | life cells\n");
    con_puts("tarot card | glyph rune | confess | scope wave | bells\n");
    con_puts("launcher/apps opens COMMAND.COM shell.\n");
}

static void cmd_ls(void) {
    char list[16][5];
    size_t n = 0;
    sigilfs_list_chamber((char *)sigilfs_current_chamber(), list, 16, &n);
    if (gfx_is_graphics()) maze_fs_render();
    con_puts("Chamber sigils:\n");
    for (size_t i = 0; i < n; i++) {
        for (int j = 0; j < 5; j++) con_putchar(list[i][j]);
        con_putchar('\n');
    }
}

static void cmd_ps(void) {
    if (gfx_is_graphics()) cube_ps_render(6);
    else cube_ps_render(4);
    con_puts("Processes spin on the cube.\n");
}

bool commands_dispatch(const char *line) {
    if (!line || !*line) return false;
    if (line_has(line, "help") || line_has(line, "verse")) { cmd_help(); return true; }
    if (line_has(line, "runs") && line_has(line, "now")) { cmd_ps(); return true; }
    if (line_has(line, "syllables") && line_has(line, "here")) { cmd_ls(); return true; }
    if (line_has(line, "sleeping") && line_has(line, "task")) {
        con_puts("No tasks to slay yet.\n"); return true;
    }
    if (line_has(line, "inscribe")) {
        sigilfs_create("NEW01", "sigil", 5);
        con_puts("Inscribed sigil NEW01\n"); return true;
    }
    if (line_has(line, "invoke") || line_has(line, "sacred")) {
        char buf[128]; size_t n = 0;
        if (sigilfs_read("HELP_", buf, sizeof(buf)-1, &n)) {
            buf[n] = 0; con_puts(buf); con_putchar('\n');
        } else con_puts("Sigil silent.\n");
        return true;
    }
    if (line_has(line, "enter") && line_has(line, "chamber")) {
        sigilfs_enter_chamber("ROOT_"); maze_fs_render(); return true;
    }
    if (line_has(line, "leave") && line_has(line, "chamber")) {
        sigilfs_leave_chamber(); con_puts("Left chamber.\n"); return true;
    }
    if (line_has(line, "plasma") || (line_has(line, "storm") && !line_has(line, "sigil"))) {
        app_plasma_open(); con_puts("Plasma summoned.\n"); return true;
    }
    if (line_has(line, "starfield") || (line_has(line, "star") && line_has(line, "gate"))) {
        app_starfield_open(); con_puts("Starfield opened.\n"); return true;
    }
    if (line_has(line, "matrix") || line_has(line, "rain")) {
        app_matrix_open(); con_puts("Matrix rain falls.\n"); return true;
    }
    if (line_has(line, "fire") && line_has(line, "paint")) {
        app_fire_open(); con_puts("Fire paints the void.\n"); return true;
    }
    if (line_has(line, "mandel") || line_has(line, "fractal")) {
        app_mandel_open(); con_puts("Mandelbrot dreams.\n"); return true;
    }
    if (line_has(line, "clear") || line_has(line, "cleanse")) {
        if (gfx_is_graphics()) gcon_clear();
        con_puts("Screen cleansed.\n"); return true;
    }
    if (line_has(line, "banish")) {
        con_puts("Close windows with X or Esc.\n"); return true;
    }
    if (line_has(line, "sigil") && line_has(line, "storm")) {
        app_sigilstorm_open(); con_puts("Sigil storm!\n"); return true;
    }
    if (line_has(line, "launcher") || line_has(line, "apps")) {
        terminal_open(); return true;
    }
    if (line_has(line, "clock") || line_has(line, "time")) {
        app_clock_open(); return true;
    }
    if (line_has(line, "calc") || line_has(line, "calculator")) {
        app_calc_open(); return true;
    }
    if (line_has(line, "notepad") || line_has(line, "notes") || line_has(line, "write")) {
        app_notepad_open(); return true;
    }
    if (line_has(line, "files") || line_has(line, "browse")) {
        app_files_open(); return true;
    }
    if (line_has(line, "sysmon") || line_has(line, "monitor") || line_has(line, "stats")) {
        app_sysmon_open(); return true;
    }
    if (line_has(line, "paint") || line_has(line, "draw")) {
        app_paint_open(); return true;
    }
    if (line_has(line, "snake")) {
        app_snake_open(); return true;
    }
    if (line_has(line, "about")) {
        app_about_open(); return true;
    }
    if (line_has(line, "settings") || line_has(line, "config")) {
        app_settings_open(); return true;
    }
    if (line_has(line, "calendar") || line_has(line, "month")) {
        app_calendar_open(); return true;
    }
    if (line_has(line, "oracle") || line_has(line, "godword") || line_has(line, "god")) {
        app_oracle_open(); return true;
    }
    if (line_has(line, "eight") || line_has(line, "magic") || line_has(line, "ball")) {
        app_eightball_open(); return true;
    }
    if (line_has(line, "donut") || line_has(line, "torus")) {
        app_donut_open(); return true;
    }
    if (line_has(line, "dvd") || line_has(line, "logo")) {
        app_dvd_open(); return true;
    }
    if (line_has(line, "life") || line_has(line, "cells")) {
        app_life_open(); return true;
    }
    if (line_has(line, "tarot") || line_has(line, "card")) {
        app_tarot_open(); return true;
    }
    if (line_has(line, "glyph") || line_has(line, "rune")) {
        app_glyph_open(); return true;
    }
    if (line_has(line, "confess") || line_has(line, "booth")) {
        app_confess_open(); return true;
    }
    if (line_has(line, "scope") || line_has(line, "wave")) {
        app_scope_open(); return true;
    }
    if (line_has(line, "bells") || line_has(line, "chime")) {
        app_bells_open(); return true;
    }
    return false;
}
