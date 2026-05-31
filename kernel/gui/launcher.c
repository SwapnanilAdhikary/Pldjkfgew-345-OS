#include "launcher.h"
#include "desktop.h"
#include "wm.h"

void launcher_open(void) {
    terminal_open();
}

void launcher_on_window_closed(window_t *w) {
    (void)w;
}
