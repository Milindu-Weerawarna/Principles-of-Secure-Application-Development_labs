#include <string.h>
#include "dac.h"

const char *op_name(Operation op)
{
    switch (op) {
        case OP_READ:  return "read";
        case OP_WRITE: return "write";
        case OP_EXEC:  return "execute";
        default:       return "unknown";
    }
}

/* perms layout, 0-indexed:
 *   0 1 2   owner  r w x
 *   3 4 5   group  r w x
 *   6 7 8   other  r w x
 */
int dac_check(const User *u, const VFile *f, Operation op, const char **class_out)
{
    if (u == NULL || f == NULL)
        return 0;

    /* root bypasses all DAC checks - matches real Linux superuser behaviour */
    if (user_is_root(u)) {
        if (class_out) *class_out = "root";
        return 1;
    }

    int base;                 /* index of the triplet that applies to u */
    const char *cls;

    if (strcmp(u->username, f->owner) == 0) {
        base = 0;
        cls = "owner";
    } else if (user_in_group(u, f->group)) {
        base = 3;
        cls = "group";
    } else {
        base = 6;
        cls = "other";
    }

    if (class_out) *class_out = cls;

    int offset;
    switch (op) {
        case OP_READ:  offset = 0; break;
        case OP_WRITE: offset = 1; break;
        case OP_EXEC:  offset = 2; break;
        default:       return 0;
    }

    char bit = f->perms[base + offset];
    return (bit != '-');
}
