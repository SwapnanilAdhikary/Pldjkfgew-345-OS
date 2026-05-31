/* Host QA: mirrors commands.c keyword rules (line_has). */
#include <stdio.h>
#include <stdbool.h>
#include <string.h>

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

static bool dispatch_match(const char *line) {
    if (!line || !*line) return false;
    if (line_has(line, "help") || line_has(line, "verse")) return true;
    if (line_has(line, "runs") && line_has(line, "now")) return true;
    if (line_has(line, "syllables") && line_has(line, "here")) return true;
    if (line_has(line, "sleeping") && line_has(line, "task")) return true;
    if (line_has(line, "inscribe")) return true;
    if (line_has(line, "invoke") || line_has(line, "sacred")) return true;
    if (line_has(line, "enter") && line_has(line, "chamber")) return true;
    if (line_has(line, "leave") && line_has(line, "chamber")) return true;
    if (line_has(line, "plasma") || (line_has(line, "storm") && !line_has(line, "sigil"))) return true;
    if (line_has(line, "starfield") || (line_has(line, "star") && line_has(line, "gate"))) return true;
    if (line_has(line, "matrix") || line_has(line, "rain")) return true;
    if (line_has(line, "fire") && line_has(line, "paint")) return true;
    if (line_has(line, "mandel") || line_has(line, "fractal")) return true;
    if (line_has(line, "clear") || line_has(line, "cleanse")) return true;
    if (line_has(line, "banish")) return true;
    if (line_has(line, "sigil") && line_has(line, "storm")) return true;
    if (line_has(line, "launcher") || line_has(line, "apps")) return true;
    if (line_has(line, "clock") || line_has(line, "time")) return true;
    if (line_has(line, "calc") || line_has(line, "calculator")) return true;
    if (line_has(line, "notepad") || line_has(line, "notes") || line_has(line, "write")) return true;
    if (line_has(line, "files") || line_has(line, "browse")) return true;
    if (line_has(line, "sysmon") || line_has(line, "monitor") || line_has(line, "stats")) return true;
    if (line_has(line, "paint") || line_has(line, "draw")) return true;
    if (line_has(line, "snake")) return true;
    if (line_has(line, "about")) return true;
    if (line_has(line, "settings") || line_has(line, "config")) return true;
    if (line_has(line, "calendar") || line_has(line, "month")) return true;
    if (line_has(line, "oracle") || line_has(line, "godword") || line_has(line, "god")) return true;
    if (line_has(line, "eight") || line_has(line, "magic") || line_has(line, "ball")) return true;
    if (line_has(line, "donut") || line_has(line, "torus")) return true;
    if (line_has(line, "dvd") || line_has(line, "logo")) return true;
    if (line_has(line, "life") || line_has(line, "cells")) return true;
    if (line_has(line, "tarot") || line_has(line, "card")) return true;
    if (line_has(line, "glyph") || line_has(line, "rune")) return true;
    if (line_has(line, "confess") || line_has(line, "booth")) return true;
    if (line_has(line, "scope") || line_has(line, "wave")) return true;
    if (line_has(line, "bells") || line_has(line, "chime")) return true;
    return false;
}

typedef struct { const char *line; const char *cmd; } case_t;

static const case_t positive[] = {
    {"help me please now", "help"},
    {"show verse of code", "verse"},
    {"show me what runs now", "runs+now"},
    {"five syllables here today", "syllables+here"},
    {"end the sleeping task now", "sleeping+task"},
    {"inscribe new sigil", "inscribe"},
    {"invoke the sacred sigil", "invoke/sacred"},
    {"enter the chamber now", "enter+chamber"},
    {"leave the chamber now", "leave+chamber"},
    {"summon the plasma storm", "plasma"},
    {"open the starfield gate", "star+gate"},
    {"matrix rain falls down", "matrix/rain"},
    {"paint the screen with fire", "fire+paint"},
    {"mandel fractal set", "mandel/fractal"},
    {"clear the screen now", "clear"},
    {"cleanse the chamber", "cleanse"},
    {"banish all windows", "banish"},
    {"sigil storm rising", "sigil+storm"},
    {"open launcher grid", "launcher"},
    {"open apps menu", "apps"},
    {"open clock now", "clock"},
    {"what time is it", "time"},
    {"open calc tool", "calc"},
    {"open calculator app", "calculator"},
    {"open notepad file", "notepad"},
    {"write notes here", "notes/write"},
    {"browse files now", "files/browse"},
    {"sysmon stats panel", "sysmon"},
    {"monitor system load", "monitor"},
    {"show stats please", "stats"},
    {"paint draw canvas", "paint/draw"},
    {"play snake game", "snake"},
    {"about pldjk os now", "about"},
    {"open settings panel", "settings"},
    {"change config value", "config"},
    {"calendar month view", "calendar/month"},
    {"oracle speaks god", "oracle/god"},
    {"godword divine", "godword"},
    {"eight ball says yes", "eight/ball"},
    {"magic eight ball", "magic"},
    {"holy donut torus", "donut/torus"},
    {"dvd logo bounces", "dvd/logo"},
    {"life cells evolve", "life/cells"},
    {"tarot card draw", "tarot/card"},
    {"glyph rune art", "glyph/rune"},
    {"confess in booth", "confess/booth"},
    {"scope wave form", "scope/wave"},
    {"desktop bells chime", "bells/chime"},
    {0, 0}
};

static const char *negative[] = {
    "hello world",
    "random garbage text",
    "fire only",
    "",
    0
};

int main(void) {
    int ok = 0, fail = 0;
    for (int i = 0; positive[i].line; i++) {
        if (!dispatch_match(positive[i].line)) {
            printf("FAIL expected match: \"%s\" (%s)\n", positive[i].line, positive[i].cmd);
            fail++;
        } else ok++;
    }
    for (int i = 0; negative[i]; i++) {
        if (dispatch_match(negative[i])) {
            printf("FAIL expected no match: \"%s\"\n", negative[i]);
            fail++;
        } else ok++;
    }
    /* Known ambiguity: "paint only" matches paint keyword - document */
    if (dispatch_match("paint only")) {
        printf("NOTE: \"paint only\" matches (opens Paint app) - by design\n");
    }
    printf("test_dispatch_qa: %d passed, %d failed\n", ok, fail);
    return fail ? 1 : 0;
}
