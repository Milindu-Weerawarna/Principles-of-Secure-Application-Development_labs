# CS3480 – Programming Lab 1 Report

**Registration No.:** <FILL IN YOUR REGISTRATION NUMBER>

## 1. Approach

### Environment
My primary machine is a **Windows 11 laptop**. Since both parts of this lab
require POSIX-only system calls (`fork()`, `execve()`, `execvp()`,
`waitpid()`) that have no equivalent in the native Windows C runtime, I
wrote and edited the source files on Windows but did **all compiling and
execution inside a Kali Linux virtual machine**. Every terminal
transcript, test run, and debugging session referenced below was carried
out on that Kali VM using `gcc`.

### Part 1 – `lab1p1`
The task was to run several commands, separated by a `+` token, one after
another, mimicking what a user typing them individually in a shell would
see. My approach:

1. Parse `argv[1..]` into groups, splitting on any argument that is
   exactly `"+"`.
2. Treat an empty group (0 words — e.g. two consecutive `+` tokens, or a
   leading/trailing `+`) specially, per the assignment's instruction to
   substitute `/bin/true` for empty input.
3. For each group, `fork()` a child process. The child calls `execve()`
   directly with the full binary path (as required — `execve()` does not
   perform a `PATH` search, unlike `execvp()`), passing `environ` as the
   environment.
4. The **parent waits** for each child (`waitpid()`) before moving on to
   the next group. This was a deliberate design choice: the assignment's
   own example has `/bin/sleep 5` appear *before* a final `echo`, and the
   expected output order only makes sense if execution is sequential
   (otherwise the final echo could print before the sleep finished). This
   also mirrors how commands chained with `;` behave in a real shell.
5. Errors from `fork()`, `execve()`, and `waitpid()` are reported to
   `stderr` via `fprintf(stderr, "error = %d\n", errno)` plus `perror()`,
   and each child's PID and exit status are printed once it finishes.

### Part 2 – `lab1p2`
The task was to build a small "templated" command runner. My approach:

1. Store the command-line arguments as a **template**, counting how many
   tokens are exactly `"%"` (validated to be between 1 and 8, per the
   assignment's stated maximum).
2. Read `stdin` line by line with `getline()` until EOF (`Ctrl-D`).
3. Split each line into words on whitespace using `strtok()`.
4. Walk the template left to right: literal tokens are copied as-is;
   each `%` token is replaced by the next available word from the current
   line. If a line runs out of words before all `%`s are filled, the
   remaining placeholders are **dropped entirely** from the final
   command rather than replaced with an empty string — this matches the
   spec ("any number of input words less than or equal to the indicated
   number of %") and is exactly what makes Example 2 in the assignment
   work: a template with six `%` can still be driven by shorter lines like
   `-c a.c` (2 words), producing `gcc -c a.c`, right through to a longer
   line like `-o a.o b.o c.o` (4 words) producing `gcc -o a.o b.o c.o`.
5. The resulting command is run once per line via `fork()` + `execvp()` +
   `waitpid()`. `execvp()` was chosen over `execve()` here so that plain
   command names (`gcc`) resolve via `PATH`, matching the assignment's
   examples which don't give a full path for `gcc`.
6. Extra safety checks: a line with more words than placeholders prints a
   warning and ignores the extras; a template with no `%` or more than 8
   `%` is rejected up front with an error message.

## 2. Challenges Faced and How I Resolved Them

**1. Native Windows compilation was impossible.**
My first attempt to compile on Windows failed immediately with
`fatal error: sys/wait.h: No such file or directory`, since MinGW/MSVC has
no `fork()`/`wait()` support at all. I resolved this by moving all
building and testing into my Kali Linux VM, which I used for the rest of
the assignment.

**2. Multi-line shell input being split into separate commands.**
When manually typing the long example command for `lab1p1` across
multiple terminal lines with a trailing `+` and no line-continuation
character, the shell (zsh, Kali's default) treated the first line as a
*complete* command as soon as I pressed Enter, and then interpreted the
second line as a brand-new, unrelated command. This produced confusing
partial output that looked like a bug in my program but was actually a
shell input issue. I resolved it by either typing the whole command on a
single line, or using a backslash `\` as the very last character on each
line (with no trailing spaces) to properly continue the command across
lines.

**3. `Ctrl-D` / EOF timing issues when testing `lab1p2` interactively.**
Pasting a multi-line block of test input into the terminal sometimes
caused the program to exit immediately with no output at all, and the
shell then misinterpreted the pasted filenames as new commands
(`command not found: a.c`). This turned out to be a left-over `Ctrl-D`
buffered from a previous test, which sent EOF to the *next* process
before I had typed anything into it. I resolved this by clearing the
terminal input buffer before each run, and more importantly, by switching
to **non-interactive testing** with `printf 'a.c\nb.c\nc.c\n' | ./lab1p2 ...`,
which reliably feeds input and sends EOF automatically, with no
paste-timing or buffered-keystroke problems. I used this approach for
all of the reproducible test cases in my test scripts.

**4. Misreading Example 2's intended input format.**
On first read, I assumed all the words after the six `%` placeholders in
Example 2 were meant to go on a single `stdin` line. Testing this way
produced a "line supplies more words than placeholders" warning, since a
single line with 10 words obviously can't fit into 6 placeholders. Re-reading
the assignment text more carefully clarified that the intended input was
**four separate lines** with *varying* word counts (2, 2, 2, and then 4
words), each filling only as many placeholders as it had words — which is
exactly the "0 up to N words per line" behaviour the assignment describes.
Once tested this way, the four expected `gcc` commands (three compiles and
one link with `-o`) were produced correctly.

**5. Linker error while testing with real `gcc`.**
While validating `lab1p2` end-to-end, linking `a.o`, `b.o`, `c.o` produced
`undefined reference to 'main'`. This was not a bug in `lab1p2` — my dummy
`.c` files only defined helper functions (`a_func`, `b_func`, `c_func`) and
had no `main()`, so the linker had no valid entry point. I resolved this by
adding a small `main.c` that calls all three functions, recompiling it
separately, and including `main.o` in the final `-o` link step, after
which the resulting executable ran and returned the correct combined exit
code — confirming the whole compile-then-link pipeline worked as intended.

## 3. Testing Summary

Both programs were validated with dedicated shell test scripts
(`test_lab1p1.sh`, `test_lab1p2.sh`) covering the assignment's examples as
well as boundary conditions: empty/leading/trailing separators, exceeding
the maximum word/placeholder counts, non-existent executables, and
immediate EOF with no input. All test cases produced the expected process
counts, output, and exit statuses.
