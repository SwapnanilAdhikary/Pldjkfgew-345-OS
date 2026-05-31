/* Host tool: clang -o build/mk_sigilfs tools/mk-sigilfs.c && ./build/mk_sigilfs */
#include <stdio.h>
#include <string.h>
#include <stdint.h>

#define SIGIL_LEN 5
#define BLOCK 4096
#define MAGIC 0x54524E59u

typedef struct {
    uint32_t magic;
    uint32_t version;
    uint32_t inode_count;
    uint32_t data_blocks;
    char root_sigil[SIGIL_LEN];
} super_t;

typedef struct {
    char sigil[SIGIL_LEN];
    uint32_t size;
    uint32_t block;
    uint8_t flags;
    uint8_t pad[3];
} inode_t;

int main(void) {
    unsigned char img[32 * 512];
    memset(img, 0, sizeof(img));
    super_t *sb = (super_t *)img;
    sb->magic = MAGIC;
    sb->version = 1;
    sb->inode_count = 2;
    sb->data_blocks = 1;
    memcpy(sb->root_sigil, "ROOT_", SIGIL_LEN);
    inode_t *in = (inode_t *)(img + BLOCK);
    memcpy(in[0].sigil, "HELP_", SIGIL_LEN);
    in[0].size = 26;
    in[0].block = 0;
    in[0].flags = 1;
    memcpy(in[1].sigil, "DEMO_", SIGIL_LEN);
    in[1].flags = 2;
    char *data = (char *)(img + BLOCK * 2);
    memcpy(data, "Pldjkfgew@345: speak here.\n", 27);
    FILE *f = fopen("build/sigilfs.bin", "wb");
    if (!f) return 1;
    fwrite(img, 1, sizeof(img), f);
    fclose(f);
    printf("mk-sigilfs: build/sigilfs.bin\n");
    return 0;
}
