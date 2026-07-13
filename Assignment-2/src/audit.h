#ifndef AUDIT_H
#define AUDIT_H

/* Initialise the audit subsystem. logfile_path may be NULL to disable
 * writing to disk (in-memory log is still kept). */
void audit_init(const char *logfile_path);
void audit_close(void);

/* Records one access-control decision. allowed: 1 = ALLOWED, 0 = DENIED. */
void audit_log(const char *username, const char *operation,
                const char *filename, int allowed, const char *detail);

/* Records a general administrative event (user/group/file creation, chmod, login...) */
void audit_event(const char *actor, const char *event, const char *detail);

/* Prints the in-memory audit trail to stdout. */
void audit_print(void);

#endif /* AUDIT_H */
