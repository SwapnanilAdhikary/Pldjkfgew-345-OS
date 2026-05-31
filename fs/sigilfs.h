#ifndef SIGILFS_H
#define SIGILFS_H

#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>

#define SIGIL_LEN 5
#define SIGILFS_MAGIC 0x54524E59u
#define SIGILFS_BLOCK 4096

typedef struct {
    uint32_t magic;
    uint32_t version;
    uint32_t inode_count;
    uint32_t data_blocks;
    char     root_sigil[SIGIL_LEN];
} sigilfs_super_t;

bool sigilfs_mount(void *disk_base);
bool sigilfs_create(const char sigil[SIGIL_LEN], const void *data, size_t len);
bool sigilfs_read(const char sigil[SIGIL_LEN], void *buf, size_t max, size_t *out);
bool sigilfs_list_chamber(char chamber[SIGIL_LEN], char (*out)[SIGIL_LEN], size_t max, size_t *count);
bool sigilfs_enter_chamber(const char sigil[SIGIL_LEN]);
bool sigilfs_leave_chamber(void);
uint32_t sigilfs_chamber_count(void);
const char *sigilfs_current_chamber(void);

#endif
