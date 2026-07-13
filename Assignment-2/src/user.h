#ifndef USER_H
#define USER_H

#include "common.h"

typedef struct {
    char name[NAME_LEN];
    int  gid;
} Group;

typedef struct {
    char username[NAME_LEN];
    int  uid;
    char group[NAME_LEN];   /* each user belongs to exactly one group */
} User;

/* subsystem lifecycle */
void user_subsystem_init(void);

/* group management */
Group *group_create(const char *name);
Group *group_find(const char *name);
void   group_list(void);

/* user management */
User *user_create(const char *username, const char *groupname);
User *user_find(const char *username);
void  user_list(void);

/* session management */
int   user_login(const char *username);   /* returns 1 on success */
void  user_logout(void);
User *current_user(void);

/* helpers */
int   user_is_root(const User *u);          /* uid 0 == root, bypasses DAC */
int   user_in_group(const User *u, const char *groupname);

#endif /* USER_H */
