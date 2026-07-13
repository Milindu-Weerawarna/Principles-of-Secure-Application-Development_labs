#ifndef DAC_H
#define DAC_H

#include "user.h"
#include "vfs.h"

typedef enum {
    OP_READ = 0,
    OP_WRITE,
    OP_EXEC
} Operation;

const char *op_name(Operation op);

/* Determines whether user u is permitted to perform op on file f
 * according to the DAC permission string.
 * Returns 1 if allowed, 0 if denied.
 * class_out (if non-NULL) receives "owner", "group", "other" or "root". */
int dac_check(const User *u, const VFile *f, Operation op, const char **class_out);

#endif /* DAC_H */
