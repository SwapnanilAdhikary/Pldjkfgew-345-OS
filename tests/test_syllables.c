#include <stdio.h>
#include <assert.h>
#include "syllables.h"

int main(void) {
    assert(syllable_count_word("show") == 1);
    assert(syllable_count_word("syllables") == 3);
    assert(syllable_count_phrase("show me") >= 2);
    printf("test_syllables: OK\n");
    return 0;
}
