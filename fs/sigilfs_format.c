/* Host/tool and kernel: build preformatted SigilFS image */
#include "sigilfs.h"
#include <stdint.h>
#include <stddef.h>

#ifdef HOST_MKFS

#include <stdio.h>
#include <string.h>

int main(void) {
    unsigned char img[SIGILFS_BLOCK * 4];
    memset(img, 0, sizeof(img));
    sigilfs_super_t *sb = (sigilfs_super_t *)img;
    sb->magic = SIGILFS_MAGIC;
    sb->version = 1;
    sb->inode_count = 2;
    sb->data_blocks = 2;
    memcpy(sb->root_sigil, "ROOT_", SIGIL_LEN);
    FILE *f = fopen("build/sigilfs.bin", "wb");
    if (!f) return 1;
    fwrite(img, 1, sizeof(img), f);
    fclose(f);
    return 0;
}

#endif
