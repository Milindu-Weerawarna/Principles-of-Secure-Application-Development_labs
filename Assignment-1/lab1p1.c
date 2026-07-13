/*
 * CS3480 - Principles of Secure Application Development
 * Programming Lab 1 - Part 1
 *
 * lab1p1.c
 *
 * Purpose:
 *   Mimic a tiny "shell" that takes a single command line made up of
 *   several sub-commands separated by the token "+", and runs each
 *   sub-command as a separate child process using fork() + execve().
 *
 * Example:
 *   ./lab1p1 /bin/echo Linux is cool + /bin/echo But I am sleepy + \
 *             /bin/echo Going to sleep now + /bin/sleep 5 + \
 *             /bin/echo Now I am awake
 *
 *   This runs, one after another (waiting for each to finish before
 *   starting the next, so the output order matches the order given):
 *       /bin/echo Linux is cool
 *       /bin/echo But I am sleepy
 *       /bin/echo Going to sleep now
 *       /bin/sleep 5
 *       /bin/echo Now I am awake
 *
 * Notes handled from the assignment:
 *   1. execve() is used to run the target binaries (full path required,
 *      e.g. /bin/echo, /bin/sleep).
 *   2. Sub-commands (the tokens between consecutive '+' characters) can
 *      have between 0 and 8 words.
 *   3. An empty sub-command (0 words, e.g. two consecutive '+' signs,
 *      or a '+' at the very start/end) is replaced with "/bin/true".
 *   4. Errors are reported to stderr with fprintf(stderr, "error = %d\n", errno);
 *
 * Build:
 *   gcc -Wall -Wextra -o lab1p1 lab1p1.c
 *
 * Run:
 *   ./lab1p1 /bin/echo hello + /bin/echo world
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <errno.h>
#include <sys/types.h>
#include <sys/wait.h>

/* Maximum number of words allowed in a single sub-command, as stated in
 * the assignment (0 to 8 words). We keep one extra slot for the NULL
 * terminator required by execve(). */
#define MAX_WORDS_PER_CMD 8
#define MAX_ARGV_SLOTS (MAX_WORDS_PER_CMD + 1) /* +1 for NULL terminator */

/* External environ pointer, needed because we call execve() explicitly
 * (execve does not inherit the caller's environment automatically like
 * execv/execvp do - we must pass it ourselves). */
extern char **environ;

/*
 * run_one_command()
 *   Forks a child process and uses execve() to run "argv_cmd" (a NULL
 *   terminated array of strings, argv_cmd[0] being the path to the
 *   executable). The parent waits for the child to finish before
 *   returning, so that sub-commands run in the order they were given.
 *
 * Returns 0 on success, -1 if fork() failed.
 */
static int run_one_command(char *argv_cmd[])
{
    pid_t pid;
    int status;

    pid = fork();

    if (pid < 0) {
        /* fork() failed */
        fprintf(stderr, "error = %d\n", errno);
        perror("fork");
        return -1;
    }

    if (pid == 0) {
        /* ---- Child process ---- */
        execve(argv_cmd[0], argv_cmd, environ);

        /* execve() only returns if it failed. */
        fprintf(stderr, "error = %d\n", errno);
        perror("execve");
        _exit(127); /* standard "command not found / exec failed" code */
    }

    /* ---- Parent process ---- */
    if (waitpid(pid, &status, 0) < 0) {
        fprintf(stderr, "error = %d\n", errno);
        perror("waitpid");
        return -1;
    }

    if (WIFEXITED(status)) {
        fprintf(stderr, "[pid %d] exited with status %d\n",
                pid, WEXITSTATUS(status));
    } else if (WIFSIGNALED(status)) {
        fprintf(stderr, "[pid %d] killed by signal %d\n",
                pid, WTERMSIG(status));
    }

    return 0;
}

int main(int argc, char *argv[])
{
    if (argc < 2) {
        fprintf(stderr,
                "Usage: %s <cmd1 args...> + <cmd2 args...> + ...\n",
                argv[0]);
        exit(EXIT_FAILURE);
    }

    /* argv_cmd holds the words of the sub-command currently being
     * built, plus room for a terminating NULL pointer. */
    char *argv_cmd[MAX_ARGV_SLOTS];
    int word_count = 0; /* number of words collected so far for the
                           current sub-command */

    for (int i = 1; i <= argc; i++) {
        /* We iterate one past argc so that the "end of input" also
         * triggers processing of the last accumulated sub-command,
         * exactly as if a trailing '+' were present. */
        int is_separator = (i == argc) || (strcmp(argv[i], "+") == 0);

        if (is_separator) {
            if (word_count == 0) {
                /* Empty sub-command -> use /bin/true as instructed. */
                argv_cmd[0] = "/bin/true";
                argv_cmd[1] = NULL;
            } else {
                argv_cmd[word_count] = NULL;
            }

            if (run_one_command(argv_cmd) < 0) {
                fprintf(stderr,
                        "Warning: failed to run a sub-command, continuing...\n");
            }

            word_count = 0; /* reset for next sub-command */
        } else {
            if (word_count >= MAX_WORDS_PER_CMD) {
                fprintf(stderr,
                        "error: sub-command exceeds max of %d words, "
                        "ignoring extra word '%s'\n",
                        MAX_WORDS_PER_CMD, argv[i]);
                continue;
            }
            argv_cmd[word_count] = argv[i];
            word_count++;
        }
    }

    return 0;
}
