#include "vga.h"
#include "keyboard.h"
#include "haiku.h"
#include "commands.h"
#include "weird/music_log.h"

void shell_run(void) {
    char line[128];
    vga_set_color(11, 0);
    vga_puts("Pldjkfgew@345 OS haiku shell\n");
    vga_set_color(7, 0);
    vga_puts("Speak: 5|7|5 syllables (use | between phrases)\n");
    vga_puts("Click QEMU window, then type. Press Enter to run.\n");

    for (;;) {
        vga_puts("> ");
        /* Keyboard input is interrupt-driven (IRQ1 fills the line buffer).
         * hlt parks the CPU until the next interrupt -- a keystroke wakes it
         * directly, so input never depends on the timer -- then we re-check for
         * a completed line. The sti guards against ever halting with interrupts
         * masked, which would otherwise hang here forever. */
        while (!keyboard_has_line())
            __asm__ volatile("sti; hlt");
        if (!keyboard_read_line(line, sizeof(line)))
            continue;
        bool ran = commands_dispatch(line);
        if (!ran && line[0] && !haiku_validate_line(line)) {
            vga_set_color(12, 0);
            vga_puts(haiku_error_poem());
            vga_putchar('\n');
            vga_set_color(7, 0);
            music_log_printk(3);
            continue;
        }
        if (ran || haiku_validate_line(line)) music_log_printk(0);
        if (!ran) commands_dispatch(line);
    }
}
