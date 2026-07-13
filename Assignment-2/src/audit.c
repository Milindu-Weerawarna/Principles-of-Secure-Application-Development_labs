#include <stdio.h>
#include <string.h>
#include <time.h>
#include "audit.h"
#include "common.h"

static char log_lines[MAX_LOG][LINE_LEN];
static int  log_count = 0;
static FILE *log_fp = NULL;

static void timestamp(char *buf, size_t buflen)
{
    time_t t = time(NULL);
    struct tm *lt = localtime(&t);
    strftime(buf, buflen, "%Y-%m-%d %H:%M:%S", lt);
}

void audit_init(const char *logfile_path)
{
    log_count = 0;
    log_fp = NULL;
    if (logfile_path != NULL) {
        log_fp = fopen(logfile_path, "w");
        if (log_fp == NULL)
            fprintf(stderr, "[audit] warning: could not open '%s' for writing\n", logfile_path);
    }
}

void audit_close(void)
{
    if (log_fp != NULL) {
        fclose(log_fp);
        log_fp = NULL;
    }
}

static void store_and_emit(const char *line)
{
    if (log_count < MAX_LOG) {
        strncpy(log_lines[log_count], line, LINE_LEN - 1);
        log_lines[log_count][LINE_LEN - 1] = '\0';
        log_count++;
    }
    if (log_fp != NULL) {
        fprintf(log_fp, "%s\n", line);
        fflush(log_fp);
    }
}

void audit_log(const char *username, const char *operation,
                const char *filename, int allowed, const char *detail)
{
    char ts[32];
    timestamp(ts, sizeof(ts));

    char line[LINE_LEN];
    snprintf(line, sizeof(line), "[%s] user=%-10s op=%-8s file=%-16s result=%-7s %s",
              ts, username, operation, filename,
              allowed ? "ALLOWED" : "DENIED",
              detail ? detail : "");

    printf("%s\n", line);
    store_and_emit(line);
}

void audit_event(const char *actor, const char *event, const char *detail)
{
    char ts[32];
    timestamp(ts, sizeof(ts));

    char line[LINE_LEN];
    snprintf(line, sizeof(line), "[%s] user=%-10s event=%-10s %s",
              ts, actor ? actor : "system", event, detail ? detail : "");

    printf("%s\n", line);
    store_and_emit(line);
}

void audit_print(void)
{
    printf("---- AUDIT TRAIL (%d entries) ----\n", log_count);
    for (int i = 0; i < log_count; i++)
        printf("%s\n", log_lines[i]);
    printf("-----------------------------------\n");
}
