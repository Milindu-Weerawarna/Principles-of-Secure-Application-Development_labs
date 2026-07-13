#ifndef VFS_H
#define VFS_H

#include "common.h"

typedef struct {
    char filename[NAME_LEN * 2];
    char owner[NAME_LEN];      /* owner username */
    char group[NAME_LEN];      /* owning group   */
    char perms[PERM_LEN];      /* "rwxrwxrwx"    */
    char content[CONTENT_LEN];
} VFile;

void   vfs_init(void);
VFile *vfs_create_file(const char *filename, const char *owner,
                        const char *group, const char *perms);
VFile *vfs_find_file(const char *filename);
int    vfs_delete_file(const char *filename); /* returns 1 on success */
void   vfs_list_files(void);

/* metadata mutators - caller is expected to have already checked
 * that the operation is permitted (only owner or root may call these) */
int vfs_chmod(VFile *f, const char *new_perms);
int vfs_chown(VFile *f, const char *new_owner);
int vfs_chgrp(VFile *f, const char *new_group);

int vfs_is_valid_perm_string(const char *perms);

#endif /* VFS_H */
