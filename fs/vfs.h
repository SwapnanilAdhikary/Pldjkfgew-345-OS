#ifndef VFS_H
#define VFS_H

#include <stdbool.h>

bool vfs_init(void *sigilfs_disk);
bool vfs_mount_sigilfs(void);

#endif
