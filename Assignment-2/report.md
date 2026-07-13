# Linux Security Control Simulator — Report

## 1. Overview

This project implements a command-line simulator, written in C, that
models Linux's Discretionary Access Control (DAC) mechanism. It lets
a user create virtual users and groups, create virtual files with
`rwxrwxrwx`-style permission strings, switch between logged-in user
sessions, and attempt read/write/execute operations. Every decision
made by the permission engine — and every administrative action — is
recorded by an audit subsystem. The simulator is organised into four
loosely-coupled subsystems, each in its own translation unit.

## 2. Architecture

```
main.c  →  user.c/.h   (users, groups, sessions)
        →  vfs.c/.h    (virtual filesystem & file metadata)
        →  dac.c/.h    (permission evaluation)
        →  audit.c/.h  (logging)
```

`main.c` provides two front ends over the same subsystems: a scripted
demo (`--demo`) that reproduces the exact scenario in the assignment
brief, and an interactive REPL that exposes each subsystem operation
as a shell-style command (`useradd`, `login`, `touch`, `chmod`,
`read`, `log`, …). Keeping the CLI thin and the logic in the
subsystem modules means the DAC engine can be reused or unit-tested
independently of the shell.

### 2.1 User Management (`user.c`)

`Group` records a name and a generated group id; `User` records a
username, a generated uid, and a single group name, matching the
assignment's requirement that each user "belong to a single group".
A fixed-size table (`MAX_USERS`, `MAX_GROUPS`) is used for simplicity,
with linear lookup by name — adequate for a teaching simulator of this
scale. A `User *logged_in_user` global models the "current session":
`user_login()` switches it, `user_logout()` clears it, and
`current_user()` is consulted by the CLI and by `dac_check()`
indirectly through the caller. A `root` account (uid 0) is created
automatically at start-up and is treated specially by the DAC engine,
mirroring the real Linux superuser, who is exempt from permission
checks.

### 2.2 Virtual Filesystem (`vfs.c`)

`VFile` stores exactly the metadata required by the brief: filename,
owner username, owning group, and a 9-character permission string
(plus a small content buffer, included so the model is extensible to
"file content" operations). `vfs_create_file()` validates the
permission string against the canonical pattern (each of the nine
positions must be the appropriate letter or `-`) before accepting it,
so malformed strings such as `"rwx"` or `"rwxrwxrwz"` are rejected
with an error rather than silently accepted. `vfs_chmod/chown/chgrp`
mutate an existing file's metadata; the CLI layer is responsible for
checking that the caller is authorised before invoking them (see
§2.4), keeping the VFS module itself policy-free.

### 2.3 DAC Permission Evaluation (`dac.c`)

`dac_check(user, file, operation, &matched_class)` is the heart of
the simulator. Given the requesting user and the target file, it:

1. Grants the request unconditionally if the user is root (uid 0),
   exactly as the Linux kernel does for the superuser.
2. Otherwise classifies the user against the file as **owner** (username
   matches the file's owner), **group** (the user's single group
   matches the file's group), or **other** (neither).
3. Selects the corresponding 3-character triplet from the 9-character
   permission string (positions 0–2 for owner, 3–5 for group, 6–8 for
   other) and checks whether the bit for the requested operation
   (`r`/`w`/`x` at offset 0/1/2 within the triplet) is set (i.e. not
   `-`).

This directly reproduces the semantics of Linux's `rwxrwxrwx` mode
bits and of functions such as the kernel's `generic_permission()`,
which likewise checks owner → group → other in that order and lets
`CAP_DAC_OVERRIDE` (root) bypass the check. The function also reports
*which* class the decision was based on, which is surfaced in the
audit log for transparency (e.g. `matched=group`).

### 2.4 Privileged metadata operations

Although not explicitly named as a "core functionality" bullet, the
brief implies file *ownership* is meaningful, so administrative
commands that change a file's security metadata are themselves gated:
`chmod` and `chgrp` require the caller to be the file's owner or
root; `chown` requires root, matching standard Unix policy (an
ordinary owner cannot give a file away). These checks live in the CLI
layer in `main.c` rather than in `vfs.c`, keeping the VFS a pure data
store and the DAC/ownership policy centralised.

### 2.5 Audit Logging (`audit.c`)

Every permission decision is logged via `audit_log()` with a
timestamp, the acting user, the operation name, the target file, the
`ALLOWED`/`DENIED` result, and a detail string containing the matched
class and the file's current owner/group/perms — enough to reconstruct
*why* a decision was made without re-running the check. Administrative
events (user/group creation, login/logout, chmod, file
creation/deletion) are logged separately via `audit_event()` using the
same timestamped format for a unified trail. Entries are both printed
to the console as they occur and appended to `audit.log` on disk, and
are retained in memory so the `log` command can reprint the full
session trail at any time, including automatically at program exit.

## 3. Demonstration scenario

The scripted demo (`./dac_sim --demo`) reproduces the assignment's
worked example and extends it:

1. Creates groups `staff`/`interns` and users `alice`, `bob` (interns),
   `carol` (staff).
2. Alice creates `report.txt` with `rw-r--r--`.
3. Alice reads/writes her own file — **ALLOWED** (owner bits).
4. Bob (different group) attempts to write — **DENIED** (other has no
   write bit); Bob reads it — **ALLOWED** (world-readable), exactly
   matching the example in the assignment brief.
5. Carol, in the same group as Alice, attempts to write — **DENIED**,
   because the group triplet does not yet have the write bit set,
   demonstrating that group membership alone is not sufficient.
6. Alice runs `chmod` to `rw-rw-r--`; Carol's write now succeeds while
   Bob's still fails, showing the effect of a live permission change.
7. A private script `rwx------` owned by Bob shows execute permission
   in action: Bob can execute it, Alice cannot, and root can still
   read it, demonstrating the superuser bypass.

All outcomes were verified by running the compiled binary; console
output and the generated `audit.log` match the expected ALLOWED/DENIED
results described above.

## 4. Design decisions & limitations

- **Fixed-size tables** instead of dynamic allocation keep the code
  simple and free of manual memory-management bugs, at the cost of a
  compile-time cap on the number of users/groups/files
  (64/64/256) — generous for a simulator/teaching tool.
- **Single group per user**, per the assignment's explicit
  requirement; Linux's supplementary-group model was intentionally
  left out of scope.
- **No directories** — the filesystem is a flat namespace of files,
  since the brief only asks for file-level permission modelling.
  Directory traversal/`x`-on-directories semantics were not required.
- **In-process only** — state is not persisted between runs (other
  than the plain-text `audit.log`); this matches the brief, which
  asks for a *simulator*, not a durable filesystem.

## 5. Conclusion

The simulator implements all four requested subsystems — user/group
management, a virtual filesystem with permission metadata, a DAC
evaluation engine that mirrors Linux's owner/group/other decision
order (including root's bypass), and a persistent, timestamped audit
log — and demonstrates them through both an automated scripted
scenario and a fully interactive shell.
