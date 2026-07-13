/*
 * CS3480 - Principles of Secure Application Development
 * Programming Lab 1 - Part 2
 *
 * lab1p2.c
 *
 * Purpose:
 *   A small shell-like tool that runs a "templated" command repeatedly.
 *   The command-line arguments given to lab1p2 form a template in which
 *   the token "%" is a placeholder. For every line read from stdin, the
 *   words on that line are substituted into the placeholders (in the
 *   order the placeholders appear in the template) and the resulting
 *   command is executed with execvp().
 *
 * Example 1 (one placeholder, one word per stdin line):
 *   $ ./lab1p2 gcc -c %
 *   a.c
 *   b.c
 *   c.c
 *   <Ctrl-D>
 *
 *   Runs, one after another:
 *       gcc -c a.c
 *       gcc -c b.c
 *       gcc -c c.c
 *
 * Example 2 (six placeholders, six words on a single stdin line):
 *   $ ./lab1p2 gcc % % % % % %
 *   -c a.c -c b.c -c c.c -o a.o b.o c.o
 *   <Ctrl-D>
 *
 *   Runs once:
 *       gcc -c a.c -c b.c -c c.c -o a.o b.o c.o
 *
 * Rules implemented:
 *   - The template may contain between 1 and MAX_PLACEHOLDERS (8) "%"
 *     tokens.
 *   - Each stdin line may supply anywhere from 0 up to that many words.
 *     Words are matched to "%" placeholders left-to-right; any
 *     placeholder that doesn't get a matching word is simply dropped
 *     from the final command (not replaced with an empty string).
 *   - If a line has MORE words than there are placeholders, the extra
 *     words are ignored with a warning printed to stderr.
 *   - execvp() is used to run the resulting command (so PATH lookup
 *     works for things like "gcc").
 *   - Input ends at EOF (Ctrl-D).
 *
 * Build:
 *   gcc -Wall -Wextra -o lab1p2 lab1p2.c
 *
 * Run:
 *   ./lab1p2 gcc -c %
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <errno.h>
#include <sys/types.h>
#include <sys/wait.h>

#define MAX_PLACEHOLDERS 8
/* Generous upper bound on the number of tokens in the final command:
 * template tokens + up to MAX_PLACEHOLDERS words + NULL terminator. */
#define MAX_TEMPLATE_TOKENS 64
#define MAX_FINAL_ARGV (MAX_TEMPLATE_TOKENS + MAX_PLACEHOLDERS + 1)
#define MAX_LINE_WORDS 64

/*
 * run_command()
 *   Forks and execvp()'s the given NULL-terminated argv array, then
 *   waits for it to finish before returning. Mirrors the approach used
 *   in lab1p1.c so behaviour/output style is consistent across both
 *   parts of the lab.
 */
static void run_command(char *cmd_argv[])
{
    pid_t pid = fork();

    if (pid < 0) {
        fprintf(stderr, "error = %d\n", errno);
        perror("fork");
        return;
    }

    if (pid == 0) {
        /* ---- Child process ---- */
        execvp(cmd_argv[0], cmd_argv);

        /* execvp() only returns on failure */
        fprintf(stderr, "error = %d\n", errno);
        perror("execvp");
        _exit(127);
    }

    /* ---- Parent process ---- */
    int status;
    if (waitpid(pid, &status, 0) < 0) {
        fprintf(stderr, "error = %d\n", errno);
        perror("waitpid");
        return;
    }

    if (WIFEXITED(status)) {
        fprintf(stderr, "[pid %d] exited with status %d\n",
                pid, WEXITSTATUS(status));
    } else if (WIFSIGNALED(status)) {
        fprintf(stderr, "[pid %d] killed by signal %d\n",
                pid, WTERMSIG(status));
    }
}

int main(int argc, char *argv[])
{
    if (argc < 2) {
        fprintf(stderr, "Usage: %s <template with %% placeholders>\n", argv[0]);
        exit(EXIT_FAILURE);
    }

    /* ---- 1. Capture the template (argv[1..argc-1]) and count '%' ---- */
    char *template_tokens[MAX_TEMPLATE_TOKENS];
    int template_len = 0;
    int placeholder_count = 0;

    for (int i = 1; i < argc; i++) {
        if (template_len >= MAX_TEMPLATE_TOKENS) {
            fprintf(stderr, "error: template too long, ignoring rest\n");
            break;
        }
        template_tokens[template_len++] = argv[i];
        if (strcmp(argv[i], "%") == 0) {
            placeholder_count++;
        }
    }

    if (placeholder_count == 0) {
        fprintf(stderr,
                "error: template must contain at least one '%%' placeholder\n");
        exit(EXIT_FAILURE);
    }

    if (placeholder_count > MAX_PLACEHOLDERS) {
        fprintf(stderr,
                "error: template has %d '%%' placeholders, max allowed is %d\n",
                placeholder_count, MAX_PLACEHOLDERS);
        exit(EXIT_FAILURE);
    }

    /* ---- 2. Read stdin, one line = one command execution ---- */
    char *line = NULL;
    size_t line_cap = 0;
    ssize_t nread;

    while ((nread = getline(&line, &line_cap, stdin)) != -1) {
        /* Strip trailing newline, if present. */
        if (nread > 0 && line[nread - 1] == '\n') {
            line[nread - 1] = '\0';
        }

        /* Split the line into whitespace-separated words. We use a
         * copy because strtok() modifies the string in place. */
        char line_copy[4096];
        strncpy(line_copy, line, sizeof(line_copy) - 1);
        line_copy[sizeof(line_copy) - 1] = '\0';

        char *words[MAX_LINE_WORDS];
        int word_count = 0;

        char *tok = strtok(line_copy, " \t");
        while (tok != NULL && word_count < MAX_LINE_WORDS) {
            words[word_count++] = tok;
            tok = strtok(NULL, " \t");
        }

        if (tok != NULL) {
            fprintf(stderr,
                    "warning: line has more than %d words, extra words ignored\n",
                    MAX_LINE_WORDS);
        }

        if (word_count > placeholder_count) {
            fprintf(stderr,
                    "warning: line supplies %d words but template only has %d "
                    "'%%' placeholders; extra words ignored\n",
                    word_count, placeholder_count);
        }

        /* ---- 3. Build the final command: substitute words into '%' ---- */
        char *final_argv[MAX_FINAL_ARGV];
        int final_len = 0;
        int word_idx = 0;

        for (int i = 0; i < template_len; i++) {
            if (strcmp(template_tokens[i], "%") == 0) {
                if (word_idx < word_count) {
                    final_argv[final_len++] = words[word_idx++];
                }
                /* else: no word available for this placeholder -> drop it */
            } else {
                final_argv[final_len++] = template_tokens[i];
            }
        }
        final_argv[final_len] = NULL;

        if (final_len == 0) {
            /* Nothing to run (shouldn't normally happen since the
             * template always has at least one non-empty token, but
             * guard anyway). */
            continue;
        }

        run_command(final_argv);
    }

    free(line);
    return 0;
}
