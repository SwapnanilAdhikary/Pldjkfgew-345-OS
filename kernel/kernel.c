#include "vga.h"
#include "boot_info.h"
#include "pit.h"
#include "keyboard.h"
#include "isr.h"
#include "mm/pmm.h"
#include "sigilfs.h"
#include "vfs.h"
#include "weird/music_log.h"
#include "mouse.h"

extern void gdt_init(void);
extern void idt_init(void);
extern void desktop_run(void);

void kernel_main(void) {
    boot_info_t *bi = BOOT_INFO_ADDR;
    vga_init();
    gdt_init();
    idt_init();
    pit_init(100);
    keyboard_init();
    mouse_init();
    music_log_init();

    uint32_t mem = bi && bi->magic == BOOT_INFO_MAGIC ? bi->mem_kb : 32768;
    pmm_init(mem);

    void *fs_disk = (void *)0x90000;
    if (bi && bi->magic == BOOT_INFO_MAGIC && bi->sigilfs_lba)
        fs_disk = (void *)bi->sigilfs_lba; /* stage2 passes phys addr here */
    if (!vfs_init(fs_disk)) {
        vga_puts("SigilFS mount failed — using RAM disk region\n");
        static char fallback[SIGILFS_BLOCK * 4];
        sigilfs_super_t *sb = (sigilfs_super_t *)fallback;
        sb->magic = 0x54524E59u;
        sb->version = 1;
        sb->inode_count = 1;
        sb->root_sigil[0]='R'; sb->root_sigil[1]='O'; sb->root_sigil[2]='O';
        sb->root_sigil[3]='T'; sb->root_sigil[4]='_';
        vfs_init(fallback);
    }

    vga_set_color(10, 0);
    printk("Pldjkfgew@345 OS kernel ready. mem=%d KB\n", mem);
    vga_set_color(7, 0);
    /* Short boot chime once; shell is silent unless panic */
    music_log_boot_done();

    interrupts_enable();
    desktop_run();
}
