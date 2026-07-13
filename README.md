# CS3480 - Principles of Secure Application Development

This folder contains the two assignment submissions for the course:

- [Assignment-1](Assignment-1/README.md)
- [Assignment-2](Assignment-2/dac_sim/README.md)

## Assignment 1

Assignment 1 contains two C programs that demonstrate Linux process control and command execution.

- `lab1p1.c` runs multiple commands in sequence, separated by `+`.
- `lab1p2.c` uses `%` placeholders in a template command and fills them from input lines.

Supporting files include the test scripts `test_lab1p1.sh` and `test_lab1p2.sh`, plus a short report in `REPORT.md`.

Build and run details are documented in [Assignment-1/README.md](Assignment-1/README.md).

## Assignment 2

Assignment 2 contains `dac_sim`, a C-based simulator for Linux Discretionary Access Control.

The project includes:

- user and group management
- a virtual filesystem with permissions
- DAC permission checks
- audit logging for access decisions and administrative actions

Build and usage instructions are documented in [Assignment-2/dac_sim/README.md](Assignment-2/dac_sim/README.md).

## Notes

- Assignment 1 targets POSIX/Linux environments and will not run natively on Windows because it depends on `fork()` and related system calls.
- Assignment 2 is designed to build with `gcc` and `make` on Linux, macOS, or WSL.

If you want, this root README can be expanded with submission notes, screenshots, or a short comparison of the two assignments.