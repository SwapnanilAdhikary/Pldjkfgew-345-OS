#include "syllables.h"
#include <stddef.h>

static int tolower_c(char c) {
    return (c >= 'A' && c <= 'Z') ? c + 32 : c;
}

typedef struct { const char *w; int s; } entry_t;

static const entry_t dict[] = {
    {"show",1},{"me",1},{"what",1},{"runs",1},{"now",1},
    {"five",1},{"syllables",3},{"here",1},
    {"end",1},{"the",1},{"sleeping",2},{"task",1},
    {"list",1},{"chamber",2},{"help",1},{"kill",1},
    {"inscribe",2},{"invoke",2},{"enter",2},{"leave",1},
    {"process",2},{"running",2},{"files",1},{"sigil",2},
    {"plasma",2},{"storm",1},{"star",1},{"starfield",2},
    {"matrix",2},{"fire",1},{"mandel",2},{"paint",1},
    {"clock",1},{"time",1},{"calc",1},{"calculator",4},
    {"notepad",2},{"notes",1},{"browse",1},{"sysmon",2},
    {"monitor",3},{"snake",1},{"about",2},{"settings",2},
    {"calendar",3},{"oracle",3},{"magic",2},{"eight",1},
    {"ball",1},{"donut",2},{"dvd",3},{"life",1},{"tarot",2},
    {"glyph",1},{"confess",2},{"scope",1},{"bells",1},
    {"draw",1},{"apps",1},{"launcher",2},{"god",1},
    {0,0}
};

static int vowel_run(const char *w) {
    int c = 0, last_v = 0;
    for (; *w; w++) {
        int v = (*w=='a'||*w=='e'||*w=='i'||*w=='o'||*w=='u'||*w=='y');
        if (v && !last_v) c++;
        last_v = v;
    }
    return c > 0 ? c : 1;
}

int syllable_count_word(const char *word) {
    if (!word || !*word) return 0;
    for (const entry_t *e = dict; e->w; e++) {
        int i = 0;
        while (word[i] && e->w[i] && tolower_c(word[i]) == e->w[i]) i++;
        if (!word[i] && !e->w[i]) return e->s;
    }
    return vowel_run(word);
}

int syllable_count_phrase(const char *phrase) {
    int total = 0;
    const char *p = phrase;
    char word[32];
    int wi = 0;
    while (*p) {
        if (*p == ' ' || *p == '\t') {
            if (wi) { word[wi]=0; total += syllable_count_word(word); wi=0; }
            p++;
            continue;
        }
        if (wi < 31) word[wi++] = *p;
        p++;
    }
    if (wi) { word[wi]=0; total += syllable_count_word(word); }
    return total;
}
