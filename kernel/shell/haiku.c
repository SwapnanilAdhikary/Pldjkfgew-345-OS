#include "haiku.h"
#include "syllables.h"
#include <stddef.h>

static const char *poems[] = {
    "Wind counts wrong syllables",
    "The gate stays closed tonight",
    "Try another verse friend",
    "Five seven five or silence",
    "Moon rejects your grammar",
    0
};

static int poem_idx;

static const char *find_char(const char *s, char c) {
    for (; *s; s++) if (*s == c) return s;
    return 0;
}

static int str_eq(const char *a, const char *b) {
    while (*a && *b && *a == *b) { a++; b++; }
    return *a == *b;
}

static bool canonical_cmd(const char *line) {
    if (str_eq(line, "show me what runs now")) return true;
    if (str_eq(line, "five syllables here")) return true;
    if (str_eq(line, "end the sleeping task")) return true;
    if (str_eq(line, "summon the plasma storm")) return true;
    if (str_eq(line, "open the starfield gate")) return true;
    if (str_eq(line, "paint the screen with fire")) return true;
    if (str_eq(line, "invoke the sacred sigil")) return true;
    if (str_eq(line, "open my desk clock now")) return true;
    if (str_eq(line, "summon the oracle god")) return true;
    if (str_eq(line, "paint with holy colors")) return true;
    if (str_eq(line, "play the desktop bells")) return true;
    return false;
}

static bool validate_greedy(const char *line) {
    const char *p = line;
    int g1 = 0, g2 = 0, g3 = 0;
    int phase = 0;
    char word[32];
    int wi = 0;

    while (1) {
        if (!*p || *p == ' ' || *p == '\t') {
            if (wi) {
                word[wi] = 0;
                int s = syllable_count_word(word);
                if (phase == 0) {
                    g1 += s;
                    if (g1 > 5) return false;
                    if (g1 == 5) phase = 1;
                } else if (phase == 1) {
                    g2 += s;
                    if (g2 > 7) return false;
                    if (g2 == 7) phase = 2;
                } else {
                    g3 += s;
                    if (g3 > 5) return false;
                }
                wi = 0;
            }
            if (!*p) break;
            p++;
            continue;
        }
        if (wi < 31) word[wi++] = *p;
        p++;
    }
    return g1 == 5 && g2 == 7 && g3 == 5;
}

bool haiku_validate_line(const char *line) {
    if (!line || !*line) return false;
    if (canonical_cmd(line)) return true;
    if (find_char(line, '|')) {
        char g1[64] = {0}, g2[64] = {0}, g3[64] = {0};
        int g = 1, i = 0;
        for (const char *p = line; *p; p++) {
            if (*p == '|') { g++; i = 0; continue; }
            if (g == 1 && i < 63) g1[i++] = *p;
            else if (g == 2 && i < 63) g2[i++] = *p;
            else if (g == 3 && i < 63) g3[i++] = *p;
        }
        return syllable_count_phrase(g1) == 5 &&
               syllable_count_phrase(g2) == 7 &&
               syllable_count_phrase(g3) == 5;
    }
    return validate_greedy(line);
}

const char *haiku_error_poem(void) {
    return poems[poem_idx++ % 5];
}
