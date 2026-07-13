# Linux DAC Security Simulator

A command-line simulator, written in C, that models how Linux's
Discretionary Access Control (DAC) system works: users and groups, a
virtual filesystem with `rwxrwxrwx`-style permission strings, a
permission-evaluation engine, and an audit log of every access decision.

## 1. Project layout

```
dac_sim/
├── Makefile
├── README.md
├── report.md            (design/functionality report)
└── src/
    ├── common.h          shared constants
    ├── user.c / user.h   user & group management, session handling
    ├── vfs.c  / vfs.h    virtual filesystem (files + metadata)
    ├── dac.c  / dac.h    DAC permission evaluation engine
    ├── audit.c/ audit.h  audit logging subsystem
    └── main.c            CLI + scripted demo scenario
```

## 2. Building

Requirements: `gcc` (or any C11 compiler) and `make`, on Linux/macOS/WSL.

```bash
cd dac_sim
make
```

This produces an executable named `dac_sim` in the project root.
`make clean` removes build artifacts and the generated `audit.log`.

## 3. Running

### 3.1 Scripted demo (recommended first run)

Runs a pre-written scenario that creates users/groups, creates files,
switches sessions, and performs several access attempts with
explanatory commentary, matching the assignment's example (Alice
creates `rw-r--r--`, Bob's write attempt is denied, etc.):

```bash
make demo
# or
./dac_sim --demo
```

### 3.2 Interactive mode

```bash
make run
# or
./dac_sim
```

You'll get a prompt `dac-sim(<user>)>`. Type `help` to see all
commands, or `demo` to run the scripted scenario from inside the
interactive shell.

#### Command reference

| Command                          | Description                                      |
|-----------------------------------|---------------------------------------------------|
| `groupadd <group>`                | create a group                                    |
| `useradd <user> <group>`          | create a user, assigning it to one group          |
| `login <user>`                    | switch the current session to that user           |
| `logout`                          | clear the current session                         |
| `whoami`                          | show the currently logged-in user                 |
| `touch <file> <perms>`            | create a file owned by the current user, e.g. `touch notes.txt rw-r--r--` |
| `chmod <file> <perms>`            | change permissions (owner or root only)           |
| `chown <file> <new_owner>`        | change file owner (root only)                     |
| `chgrp <file> <new_group>`        | change file's group (owner or root only)          |
| `read <file>` / `write <file>` / `exec <file>` | attempt the given operation on a file as the current user |
| `rm <file>`                       | delete a file (owner or root only)                |
| `ls`                              | list all virtual files and their metadata         |
| `users` / `groups`                | list all users / groups                           |
| `log`                             | print the full audit trail so far                 |
| `demo`                            | run the built-in scripted demonstration            |
| `help`                            | show the command list                             |
| `exit`                            | quit (prints final audit trail first)             |

#### Example session

```
$ ./dac_sim
dac-sim(nobody)> groupadd staff
dac-sim(nobody)> useradd alice staff
dac-sim(nobody)> useradd bob staff
dac-sim(nobody)> login alice
dac-sim(alice)> touch report.txt rw-r--r--
dac-sim(alice)> login bob
dac-sim(bob)> write report.txt
... op=write file=report.txt result=DENIED matched=other perms=rw-r--r-- owner=alice group=staff
dac-sim(bob)> read report.txt
... op=read file=report.txt result=ALLOWED matched=other perms=rw-r--r-- owner=alice group=staff
dac-sim(bob)> log
dac-sim(bob)> exit
```

## 4. Notes on the model

- A built-in `root` account (uid 0) always exists and bypasses every
  DAC check, mirroring the real Linux superuser.
- Each user belongs to exactly one group (as specified by the
  assignment); the permission string is interpreted as three
  consecutive `rwx` triplets for **owner / group / other**, exactly
  as `ls -l` displays it.
- Administrative operations that mutate metadata (`chmod`, `chown`,
  `chgrp`, `rm`) are themselves subject to a DAC-style rule: only the
  file's owner or root may perform them (root only, in the case of
  `chown`, matching standard Unix semantics).
- Every access attempt — allowed or denied — and every administrative
  event (user/group creation, login, chmod, etc.) is timestamped and
  written both to the console and to `audit.log` in the current
  working directory, and is retained in memory for the `log` command.

## 5. Extending the simulator

The subsystems are decoupled through their headers (`user.h`,
`vfs.h`, `dac.h`, `audit.h`), so extensions such as directories,
special files, ACLs, or a `setuid` bit can be added by extending
`VFile` and `dac_check()` without touching the CLI parsing logic.
