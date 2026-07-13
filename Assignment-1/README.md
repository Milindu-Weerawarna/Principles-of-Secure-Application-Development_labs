# CS3480 – Programming Lab 1: Understanding, Creating and Using Linux Processes

This archive contains two C programs demonstrating `fork()`, `execve()`/`execvp()`,
and `wait()`/`waitpid()`:

- **`lab1p1.c`** – runs a set of `+`-separated commands, one after another.
- **`lab1p2.c`** – runs a "templated" command repeatedly, filling in `%`
  placeholders from lines typed on `stdin`.

## Environment

Both programs use POSIX-only APIs (`fork`, `execve`, `execvp`, `waitpid`,
`sys/wait.h`) and **cannot be compiled or run natively on Windows** (no MinGW/MSVC
support for `fork()`). Development and testing for this submission were done
on a **Windows 11 host**, using a **Kali Linux virtual machine** for anything
that required compiling or running the code (`gcc`, the shell, and all test
runs shown in the report). Only editing/writing the source files was done on
the Windows host; every build and execution step was carried out inside the
Kali VM.

## Files

```
lab1p1.c         - Part 1 source code
test_lab1p1.sh   - Test driver script for Part 1
lab1p2.c         - Part 2 source code
test_lab1p2.sh   - Test driver script for Part 2
README.md        - This file
REPORT.md        - Short report on approach / challenges
```

## Building

Both programs are standalone C files with no external dependencies beyond
the standard C library. Build each with `gcc`:

```bash
gcc -Wall -Wextra -o lab1p1 lab1p1.c
gcc -Wall -Wextra -o lab1p2 lab1p2.c
```

(Run these inside a Linux shell — e.g. a Kali/Ubuntu VM, WSL, or any Linux
machine. They will not compile on native Windows.)

---

## Part 1 – `lab1p1`

### Usage

```bash
./lab1p1 <cmd1 arg1 arg2 ...> + <cmd2 arg1 arg2 ...> + ...
```

- Every command must be given as a **full path** to an executable
  (e.g. `/bin/echo`, `/bin/sleep`), since `execve()` does not search `PATH`.
- Commands are separated by a standalone `+` token.
- Each sub-command may have between **0 and 8 words**. An empty sub-command
  (e.g. from `+ +`, a leading `+`, or a trailing `+`) is executed as
  `/bin/true`.
- Sub-commands run **sequentially** — `lab1p1` waits for one to finish
  before starting the next, so a `/bin/sleep 5` will genuinely delay
  whatever comes after it.

### Example

```bash
./lab1p1 /bin/echo Linux is cool + /bin/echo But I am sleepy + \
          /bin/echo Going to sleep now + /bin/sleep 5 + /bin/echo Now I am awake
```

**Important:** if typing this across multiple lines, either put it all on
**one line**, or use a backslash `\` as the *very last character* on each
line (no trailing spaces after it) to continue the command — otherwise the
shell will treat each line as a separate command.

### Running the test script

```bash
chmod +x test_lab1p1.sh
./test_lab1p1.sh
```

This exercises the assignment's example plus edge cases: empty sub-commands,
a leading/trailing `+`, a non-existent executable, and a sub-command with
more than 8 words.

---

## Part 2 – `lab1p2`

### Usage

```bash
./lab1p2 <template with % placeholders>
```

Then type lines on `stdin`; each line's words are substituted into the `%`
placeholders (left to right) and the resulting command is run once per
line. End input with **Ctrl-D** (EOF) on an empty line, or by piping input
in via `printf`/a file/a heredoc.

- The template may contain **1 to 8** `%` placeholders.
- Each line may supply **0 up to that many words**. Any placeholder with
  no matching word is simply dropped from the final command (not replaced
  with an empty string).
- If a line has more words than there are placeholders, the extra words
  are ignored (with a warning printed to `stderr`).
- `execvp()` is used, so plain command names like `gcc` work via `PATH`
  (a full path is not required, unlike Part 1).

### Example 1 – one placeholder, one word per line

```bash
./lab1p2 gcc -c %
a.c
b.c
c.c
<Ctrl-D>
```

Runs: `gcc -c a.c`, then `gcc -c b.c`, then `gcc -c c.c`.

### Example 2 – six placeholders, lines with varying word counts

```bash
./lab1p2 gcc % % % % % %
-c a.c
-c b.c
-c c.c
-o a.o b.o c.o
<Ctrl-D>
```

Each line fills only as many of the 6 placeholders as it has words, giving:
`gcc -c a.c`, `gcc -c b.c`, `gcc -c c.c`, `gcc -o a.o b.o c.o` — a
compile-then-link sequence.

### Non-interactive testing (recommended, avoids paste/Ctrl-D issues)

```bash
printf 'a.c\nb.c\nc.c\n' | ./lab1p2 gcc -c %
```

### Running the test script

```bash
chmod +x test_lab1p2.sh
./test_lab1p2.sh
```

This covers both assignment examples plus edge cases: a blank input line,
a line with more words than placeholders, a template with no `%` at all,
a template with 9 `%` (exceeds the max of 8), and immediate EOF with no
input lines.

## Error handling notes (both programs)

Both programs report errors from `fork()`, `execve()`/`execvp()`, and
`waitpid()` with `fprintf(stderr, "error = %d\n", errno)` followed by
`perror()`, and print each child's PID and exit status after it completes.
