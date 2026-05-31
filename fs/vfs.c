#include "vfs.h"
#include "sigilfs.h"

static void *disk;

bool vfs_init(void *sigilfs_disk) {
    disk = sigilfs_disk;
    return vfs_mount_sigilfs();
}

bool vfs_mount_sigilfs(void) {
    return sigilfs_mount(disk);
}
