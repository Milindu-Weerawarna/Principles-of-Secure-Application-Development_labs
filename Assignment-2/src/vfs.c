#include <stdio.h>
#include <string.h>
#include "vfs.h"

static VFile files[MAX_FILES];
static int   file_count = 0;

void vfs_init(void)
{
    file_count = 0;
}

int vfs_is_valid_perm_string(const char *perms)
{
    if (strlen(perms) != 9)
        return 0;
    const char *expected = "rwxrwxrwx";
    for (int i = 0; i < 9; i++) {
        char c = perms[i];
        char e = expected[i];
        if (c != e && c != '-')
            return 0;
    }
    return 1;
}

VFile *vfs_find_file(const char *filename)
{
    for (int i = 0; i < file_count; i++) {
        if (strcmp(files[i].filename, filename) == 0)
            return &files[i];
    }
    return NULL;
}

VFile *vfs_create_file(const char *filename, const char *owner,
                        const char *group, const char *perms)
{
    if (vfs_find_file(filename) != NULL) {
        printf("[vfs] file '%s' already exists\n", filename);
        return NULL;
    }
    if (!vfs_is_valid_perm_string(perms)) {
        printf("[vfs] invalid permission string '%s' (expected form rwxrwxrwx)\n", perms);
        return NULL;
    }
    if (file_count >= MAX_FILES) {
        printf("[vfs] filesystem full\n");
        return NULL;
    }
    VFile *f = &files[file_count++];
    strncpy(f->filename, filename, sizeof(f->filename) - 1);
    f->filename[sizeof(f->filename) - 1] = '\0';
    strncpy(f->owner, owner, NAME_LEN - 1);
    f->owner[NAME_LEN - 1] = '\0';
    strncpy(f->group, group, NAME_LEN - 1);
    f->group[NAME_LEN - 1] = '\0';
    strncpy(f->perms, perms, PERM_LEN - 1);
    f->perms[PERM_LEN - 1] = '\0';
    f->content[0] = '\0';
    return f;
}

int vfs_delete_file(const char *filename)
{
    for (int i = 0; i < file_count; i++) {
        if (strcmp(files[i].filename, filename) == 0) {
            for (int j = i; j < file_count - 1; j++)
                files[j] = files[j + 1];
            file_count--;
            return 1;
        }
    }
    return 0;
}

void vfs_list_files(void)
{
    printf("%-20s %-10s %-10s %-10s\n", "FILENAME", "OWNER", "GROUP", "PERMS");
    for (int i = 0; i < file_count; i++) {
        printf("%-20s %-10s %-10s %-10s\n",
               files[i].filename, files[i].owner, files[i].group, files[i].perms);
    }
}

int vfs_chmod(VFile *f, const char *new_perms)
{
    if (!vfs_is_valid_perm_string(new_perms))
        return 0;
    strncpy(f->perms, new_perms, PERM_LEN - 1);
    f->perms[PERM_LEN - 1] = '\0';
    return 1;
}

int vfs_chown(VFile *f, const char *new_owner)
{
    strncpy(f->owner, new_owner, NAME_LEN - 1);
    f->owner[NAME_LEN - 1] = '\0';
    return 1;
}

int vfs_chgrp(VFile *f, const char *new_group)
{
    strncpy(f->group, new_group, NAME_LEN - 1);
    f->group[NAME_LEN - 1] = '\0';
    return 1;
}
