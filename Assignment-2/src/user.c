#include <stdio.h>
#include <string.h>
#include "user.h"

static Group groups[MAX_GROUPS];
static int   group_count = 0;

static User  users[MAX_USERS];
static int   user_count = 0;

static User *logged_in_user = NULL;   /* current session, NULL = nobody */

static int next_uid = 1000;           /* uid 0 reserved for root */
static int next_gid = 1000;

void user_subsystem_init(void)
{
    group_count = 0;
    user_count = 0;
    logged_in_user = NULL;
    next_uid = 1000;
    next_gid = 1000;

    /* create root user/group by convention, uid 0 / gid 0 */
    Group *rg = group_create("root");
    if (rg) rg->gid = 0;

    User *root = user_create("root", "root");
    if (root) root->uid = 0;
}

Group *group_find(const char *name)
{
    for (int i = 0; i < group_count; i++) {
        if (strcmp(groups[i].name, name) == 0)
            return &groups[i];
    }
    return NULL;
}

Group *group_create(const char *name)
{
    if (group_find(name) != NULL) {
        printf("[user] group '%s' already exists\n", name);
        return NULL;
    }
    if (group_count >= MAX_GROUPS) {
        printf("[user] group table full\n");
        return NULL;
    }
    Group *g = &groups[group_count++];
    strncpy(g->name, name, NAME_LEN - 1);
    g->name[NAME_LEN - 1] = '\0';
    g->gid = next_gid++;
    return g;
}

void group_list(void)
{
    printf("GID   GROUP\n");
    for (int i = 0; i < group_count; i++)
        printf("%-5d %s\n", groups[i].gid, groups[i].name);
}

User *user_find(const char *username)
{
    for (int i = 0; i < user_count; i++) {
        if (strcmp(users[i].username, username) == 0)
            return &users[i];
    }
    return NULL;
}

User *user_create(const char *username, const char *groupname)
{
    if (user_find(username) != NULL) {
        printf("[user] user '%s' already exists\n", username);
        return NULL;
    }
    Group *g = group_find(groupname);
    if (g == NULL) {
        printf("[user] group '%s' does not exist - create it first\n", groupname);
        return NULL;
    }
    if (user_count >= MAX_USERS) {
        printf("[user] user table full\n");
        return NULL;
    }
    User *u = &users[user_count++];
    strncpy(u->username, username, NAME_LEN - 1);
    u->username[NAME_LEN - 1] = '\0';
    strncpy(u->group, groupname, NAME_LEN - 1);
    u->group[NAME_LEN - 1] = '\0';
    u->uid = next_uid++;
    return u;
}

void user_list(void)
{
    printf("UID   USERNAME        GROUP\n");
    for (int i = 0; i < user_count; i++)
        printf("%-5d %-15s %s\n", users[i].uid, users[i].username, users[i].group);
}

int user_login(const char *username)
{
    User *u = user_find(username);
    if (u == NULL) {
        printf("[user] login failed: no such user '%s'\n", username);
        return 0;
    }
    logged_in_user = u;
    printf("[user] logged in as '%s' (uid=%d, group=%s)\n", u->username, u->uid, u->group);
    return 1;
}

void user_logout(void)
{
    logged_in_user = NULL;
}

User *current_user(void)
{
    return logged_in_user;
}

int user_is_root(const User *u)
{
    return u != NULL && u->uid == 0;
}

int user_in_group(const User *u, const char *groupname)
{
    return u != NULL && strcmp(u->group, groupname) == 0;
}
