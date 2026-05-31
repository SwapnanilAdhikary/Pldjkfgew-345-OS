#include "sigilfs.h"
#include <stdint.h>
#include <stddef.h>

#define MAX_INODES 32
#define MAX_SIGILS 64

typedef struct {
    char sigil[SIGIL_LEN];
    uint32_t size;
    uint32_t block;
    uint8_t flags; /* 1=file 2=chamber */
} inode_t;

static sigilfs_super_t *sb;
static inode_t *inodes;
static char current_chamber[SIGIL_LEN];
static char chamber_children[MAX_SIGILS][SIGIL_LEN];
static size_t chamber_n;

static int sigil_cmp(const char a[SIGIL_LEN], const char b[SIGIL_LEN]) {
    for (int i = 0; i < SIGIL_LEN; i++)
        if (a[i] != b[i]) return (unsigned char)a[i] - (unsigned char)b[i];
    return 0;
}

static void sigil_copy(char dst[SIGIL_LEN], const char src[SIGIL_LEN]) {
    for (int i = 0; i < SIGIL_LEN; i++) dst[i] = src[i];
}

bool sigilfs_mount(void *disk_base) {
    sb = (sigilfs_super_t *)disk_base;
    if (sb->magic != SIGILFS_MAGIC) return false;
    inodes = (inode_t *)((char *)disk_base + SIGILFS_BLOCK);
    sigil_copy(current_chamber, sb->root_sigil);
    chamber_n = 0;
    for (uint32_t i = 0; i < sb->inode_count && chamber_n < MAX_SIGILS; i++) {
        if (inodes[i].flags & 2)
            sigil_copy(chamber_children[chamber_n++], inodes[i].sigil);
    }
    return true;
}

const char *sigilfs_current_chamber(void) { return current_chamber; }

uint32_t sigilfs_chamber_count(void) { return (uint32_t)chamber_n; }

bool sigilfs_enter_chamber(const char sigil[SIGIL_LEN]) {
    sigil_copy(current_chamber, sigil);
    chamber_n = 0;
    for (uint32_t i = 0; i < sb->inode_count && chamber_n < MAX_SIGILS; i++) {
        if ((inodes[i].flags & 2) && !sigil_cmp(inodes[i].sigil, sigil))
            sigil_copy(chamber_children[chamber_n++], inodes[i].sigil);
    }
    return true;
}

bool sigilfs_leave_chamber(void) {
    sigil_copy(current_chamber, sb->root_sigil);
    chamber_n = 0;
    for (uint32_t i = 0; i < sb->inode_count && chamber_n < MAX_SIGILS; i++) {
        if (inodes[i].flags & 1)
            sigil_copy(chamber_children[chamber_n++], inodes[i].sigil);
    }
    return true;
}

bool sigilfs_list_chamber(char chamber[SIGIL_LEN], char (*out)[SIGIL_LEN], size_t max, size_t *count) {
    (void)chamber;
    size_t n = 0;
    for (uint32_t i = 0; i < sb->inode_count && n < max; i++) {
        if (inodes[i].flags & 1) {
            sigil_copy(out[n], inodes[i].sigil);
            n++;
        }
    }
    *count = n;
    return true;
}

bool sigilfs_create(const char sigil[SIGIL_LEN], const void *data, size_t len) {
    if (sb->inode_count >= MAX_INODES) return false;
    inode_t *in = &inodes[sb->inode_count++];
    sigil_copy(in->sigil, sigil);
    in->size = (uint32_t)len;
    in->flags = 1;
    char *blk = (char *)sb + SIGILFS_BLOCK * 2 + in->block * SIGILFS_BLOCK;
    (void)blk;
    (void)data;
    return true;
}

bool sigilfs_read(const char sigil[SIGIL_LEN], void *buf, size_t max, size_t *out) {
    for (uint32_t i = 0; i < sb->inode_count; i++) {
        if (!sigil_cmp(inodes[i].sigil, sigil)) {
            size_t n = inodes[i].size < max ? inodes[i].size : max;
            char *src = (char *)sb + SIGILFS_BLOCK * 2 + inodes[i].block * SIGILFS_BLOCK;
            for (size_t j = 0; j < n; j++) ((char *)buf)[j] = src[j];
            *out = n;
            return true;
        }
    }
    return false;
}
