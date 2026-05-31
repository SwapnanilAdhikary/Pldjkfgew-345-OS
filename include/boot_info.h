#ifndef BOOT_INFO_H
#define BOOT_INFO_H

#include <stdint.h>

#define BOOT_INFO_MAGIC 0x54524E59u /* TRNY */

typedef struct {
    uint32_t magic;
    uint32_t mem_kb;
    uint8_t  boot_drive;
    uint8_t  _pad[3];
    uint32_t sigilfs_lba;
    uint32_t sigilfs_sectors;
} boot_info_t;

#define BOOT_INFO_ADDR ((boot_info_t *)0x9000)

#endif
