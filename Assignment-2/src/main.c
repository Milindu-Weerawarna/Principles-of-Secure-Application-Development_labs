#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "user.h"
#include "vfs.h"
#include "dac.h"
#include "audit.h"

/* ------------------------------------------------------------------- */
/* Helper: attempt an operation as the current logged-in user and log it */
/* ------------------------------------------------------------------- */
static void attempt_operation(const char *filename, Operation op)
{
    User *u = current_user();
    if (u == NULL) {
        printf("[error] no user is logged in - use 'login <username>' first\n");
        return;
    }
    VFile *f = vfs_find_file(filename);
    if (f == NULL) {
        printf("[error] file '%s' does not exist\n", filename);
        return;
    }

    const char *cls = "other";
    int allowed = dac_check(u, f, op, &cls);

    char detail[128];
    snprintf(detail, sizeof(detail), "matched=%s perms=%s owner=%s group=%s",
              cls, f->perms, f->owner, f->group);

    audit_log(u->username, op_name(op), filename, allowed, detail);
}

/* ------------------------------------------------------------------- */
/* Scripted demonstration scenario                                     */
/* ------------------------------------------------------------------- */
static void run_demo(void)
{
    printf("\n=================== DEMO SCENARIO START ===================\n\n");

    printf("--- Setting up groups and users ---\n");
    group_create("staff");
    group_create("interns");
    audit_event("system", "group_create", "staff");
    audit_event("system", "group_create", "interns");

    user_create("alice", "staff");
    user_create("bob", "interns");
    user_create("carol", "staff");
    audit_event("system", "user_create", "alice (group=staff)");
    audit_event("system", "user_create", "bob (group=interns)");
    audit_event("system", "user_create", "carol (group=staff)");
    printf("\n");
    user_list();
    printf("\n");
    group_list();

    printf("\n--- Alice logs in and creates a file with rw-r--r-- ---\n");
    user_login("alice");
    VFile *f1 = vfs_create_file("report.txt", "alice", "staff", "rw-r--r--");
    if (f1) audit_event("alice", "file_create", "report.txt perms=rw-r--r--");

    printf("\n--- Alice reads and writes her own file (expected: ALLOWED) ---\n");
    attempt_operation("report.txt", OP_READ);
    attempt_operation("report.txt", OP_WRITE);

    printf("\n--- Bob logs in and tries to write report.txt (expected: DENIED) ---\n");
    user_login("bob");
    attempt_operation("report.txt", OP_WRITE);

    printf("\n--- Bob tries to read report.txt (expected: ALLOWED, world-readable) ---\n");
    attempt_operation("report.txt", OP_READ);

    printf("\n--- Carol (same group 'staff' as Alice) tries to write (expected: DENIED, group has no write bit) ---\n");
    user_login("carol");
    attempt_operation("report.txt", OP_WRITE);

    printf("\n--- Alice grants group write access via chmod rw-rw-r-- ---\n");
    user_login("alice");
    VFile *f = vfs_find_file("report.txt");
    if (f) {
        vfs_chmod(f, "rw-rw-r--");
        audit_event("alice", "chmod", "report.txt -> rw-rw-r--");
    }

    printf("\n--- Carol retries write (expected: ALLOWED now) ---\n");
    user_login("carol");
    attempt_operation("report.txt", OP_WRITE);

    printf("\n--- Bob still can't write (expected: DENIED, different group) ---\n");
    user_login("bob");
    attempt_operation("report.txt", OP_WRITE);

    printf("\n--- Creating a private script owned by Bob: rwx------ ---\n");
    vfs_create_file("script.sh", "bob", "interns", "rwx------");
    audit_event("bob", "file_create", "script.sh perms=rwx------");

    printf("\n--- Bob executes his own script (expected: ALLOWED) ---\n");
    attempt_operation("script.sh", OP_EXEC);

    printf("\n--- Alice tries to execute Bob's private script (expected: DENIED) ---\n");
    user_login("alice");
    attempt_operation("script.sh", OP_EXEC);

    printf("\n--- root logs in and reads Bob's private script (expected: ALLOWED, root bypasses DAC) ---\n");
    user_login("root");
    attempt_operation("script.sh", OP_READ);

    printf("\n--- Current virtual filesystem state ---\n");
    vfs_list_files();

    printf("\n=================== DEMO SCENARIO END ===================\n");
}

/* ------------------------------------------------------------------- */
/* Interactive CLI                                                     */
/* ------------------------------------------------------------------- */
static void print_help(void)
{
    printf(
        "Available commands:\n"
        "  groupadd <group>                      create a group\n"
        "  useradd <username> <group>             create a user in a group\n"
        "  login <username>                       switch session to user\n"
        "  whoami                                 show current logged in user\n"
        "  logout                                 clear current session\n"
        "  touch <file> <perms>                   create file owned by current user\n"
        "                                          e.g. touch notes.txt rw-r--r--\n"
        "  chmod <file> <perms>                   change permissions (owner/root only)\n"
        "  chown <file> <new_owner>                change owner (root only)\n"
        "  chgrp <file> <new_group>                change group (owner/root only)\n"
        "  read <file>                            attempt read\n"
        "  write <file>                           attempt write\n"
        "  exec <file>                            attempt execute\n"
        "  rm <file>                              delete file (owner/root only)\n"
        "  ls                                      list all files\n"
        "  users                                   list all users\n"
        "  groups                                  list all groups\n"
        "  log                                     print audit trail\n"
        "  demo                                    run the scripted demo scenario\n"
        "  help                                    show this help\n"
        "  exit                                    quit\n"
    );
}

static void cli_loop(void)
{
    char line[LINE_LEN];
    char cmd[64], a1[128], a2[128];

    printf("\nType 'help' for a list of commands. Type 'demo' to run the scripted scenario.\n");

    while (1) {
        User *u = current_user();
        printf("dac-sim(%s)> ", u ? u->username : "nobody");
        fflush(stdout);

        if (fgets(line, sizeof(line), stdin) == NULL) {
            printf("\n");
            break;
        }
        /* strip newline */
        line[strcspn(line, "\n")] = '\0';
        if (line[0] == '\0') continue;

        cmd[0] = a1[0] = a2[0] = '\0';
        int n = sscanf(line, "%63s %127s %127s", cmd, a1, a2);
        if (n < 1) continue;

        if (strcmp(cmd, "exit") == 0 || strcmp(cmd, "quit") == 0) {
            break;
        } else if (strcmp(cmd, "help") == 0) {
            print_help();
        } else if (strcmp(cmd, "demo") == 0) {
            run_demo();
        } else if (strcmp(cmd, "groupadd") == 0 && n >= 2) {
            if (group_create(a1)) audit_event(u ? u->username : "system", "group_create", a1);
        } else if (strcmp(cmd, "useradd") == 0 && n >= 3) {
            if (user_create(a1, a2)) {
                char detail[128];
                snprintf(detail, sizeof(detail), "%s (group=%s)", a1, a2);
                audit_event(u ? u->username : "system", "user_create", detail);
            }
        } else if (strcmp(cmd, "login") == 0 && n >= 2) {
            if (user_login(a1)) audit_event(a1, "login", "session started");
        } else if (strcmp(cmd, "logout") == 0) {
            if (u) audit_event(u->username, "logout", "session ended");
            user_logout();
        } else if (strcmp(cmd, "whoami") == 0) {
            printf("%s\n", u ? u->username : "(nobody logged in)");
        } else if (strcmp(cmd, "touch") == 0 && n >= 3) {
            if (!u) { printf("[error] login first\n"); continue; }
            VFile *f = vfs_create_file(a1, u->username, u->group, a2);
            if (f) {
                char detail[128];
                snprintf(detail, sizeof(detail), "%s perms=%s", a1, a2);
                audit_event(u->username, "file_create", detail);
            }
        } else if (strcmp(cmd, "chmod") == 0 && n >= 3) {
            if (!u) { printf("[error] login first\n"); continue; }
            VFile *f = vfs_find_file(a1);
            if (!f) { printf("[error] no such file\n"); continue; }
            if (!user_is_root(u) && strcmp(u->username, f->owner) != 0) {
                printf("[dac] denied: only the owner or root may chmod\n");
                audit_log(u->username, "chmod", a1, 0, "not owner/root");
                continue;
            }
            if (vfs_chmod(f, a2)) {
                char detail[128];
                snprintf(detail, sizeof(detail), "%s -> %s", a1, a2);
                audit_event(u->username, "chmod", detail);
            }
        } else if (strcmp(cmd, "chown") == 0 && n >= 3) {
            if (!u) { printf("[error] login first\n"); continue; }
            VFile *f = vfs_find_file(a1);
            if (!f) { printf("[error] no such file\n"); continue; }
            if (!user_is_root(u)) {
                printf("[dac] denied: only root may chown\n");
                audit_log(u->username, "chown", a1, 0, "not root");
                continue;
            }
            if (!user_find(a2)) { printf("[error] no such user '%s'\n", a2); continue; }
            vfs_chown(f, a2);
            char detail[128];
            snprintf(detail, sizeof(detail), "%s -> owner=%s", a1, a2);
            audit_event(u->username, "chown", detail);
        } else if (strcmp(cmd, "chgrp") == 0 && n >= 3) {
            if (!u) { printf("[error] login first\n"); continue; }
            VFile *f = vfs_find_file(a1);
            if (!f) { printf("[error] no such file\n"); continue; }
            if (!user_is_root(u) && strcmp(u->username, f->owner) != 0) {
                printf("[dac] denied: only the owner or root may chgrp\n");
                audit_log(u->username, "chgrp", a1, 0, "not owner/root");
                continue;
            }
            if (!group_find(a2)) { printf("[error] no such group '%s'\n", a2); continue; }
            vfs_chgrp(f, a2);
            char detail[128];
            snprintf(detail, sizeof(detail), "%s -> group=%s", a1, a2);
            audit_event(u->username, "chgrp", detail);
        } else if (strcmp(cmd, "read") == 0 && n >= 2) {
            attempt_operation(a1, OP_READ);
        } else if (strcmp(cmd, "write") == 0 && n >= 2) {
            attempt_operation(a1, OP_WRITE);
        } else if (strcmp(cmd, "exec") == 0 && n >= 2) {
            attempt_operation(a1, OP_EXEC);
        } else if (strcmp(cmd, "rm") == 0 && n >= 2) {
            if (!u) { printf("[error] login first\n"); continue; }
            VFile *f = vfs_find_file(a1);
            if (!f) { printf("[error] no such file\n"); continue; }
            if (!user_is_root(u) && strcmp(u->username, f->owner) != 0) {
                printf("[dac] denied: only the owner or root may delete\n");
                audit_log(u->username, "delete", a1, 0, "not owner/root");
                continue;
            }
            vfs_delete_file(a1);
            audit_event(u->username, "file_delete", a1);
        } else if (strcmp(cmd, "ls") == 0) {
            vfs_list_files();
        } else if (strcmp(cmd, "users") == 0) {
            user_list();
        } else if (strcmp(cmd, "groups") == 0) {
            group_list();
        } else if (strcmp(cmd, "log") == 0) {
            audit_print();
        } else {
            printf("[error] unknown command or wrong number of arguments: '%s'\n", line);
            printf("Type 'help' for the command list.\n");
        }
    }
}

int main(int argc, char **argv)
{
    user_subsystem_init();
    vfs_init();
    audit_init("audit.log");

    printf("Linux DAC Security Simulator\n");
    printf("=============================\n");
    printf("A 'root' superuser account already exists (uid=0) and bypasses DAC checks,\n");
    printf("mirroring real Linux behaviour.\n");

    int auto_demo = 0;
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--demo") == 0) auto_demo = 1;
    }

    if (auto_demo) {
        run_demo();
        audit_close();
        return 0;
    }

    cli_loop();

    printf("\nFinal audit trail:\n");
    audit_print();
    audit_close();
    printf("Goodbye.\n");
    return 0;
}
