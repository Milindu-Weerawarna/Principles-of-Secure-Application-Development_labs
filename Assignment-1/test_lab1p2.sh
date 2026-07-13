#!/bin/bash
# CS3480 Lab 1 - Part 2
# test_lab1p2.sh
#
# Test driver for lab1p2. Builds the program if needed and exercises it
# with the two examples from the assignment sheet (using /bin/echo as a
# safe stand-in so the script doesn't depend on real .c files), plus a
# handful of edge cases: blank lines, too many words, no '%' in the
# template, and more than 8 '%' placeholders.
#
# Usage:
#   chmod +x test_lab1p2.sh
#   ./test_lab1p2.sh

set -e

BIN=./lab1p2

if [ ! -x "$BIN" ]; then
    echo "Building lab1p2..."
    gcc -Wall -Wextra -o lab1p2 lab1p2.c
fi

echo "===================================================="
echo "Test 1: Example 1 - one placeholder, one word per line"
echo "  ./lab1p2 gcc -c %   with stdin: a.c / b.c / c.c"
echo "===================================================="
printf 'a.c\nb.c\nc.c\n' | $BIN /bin/echo gcc -c %

echo
echo "===================================================="
echo "Test 2: Example 2 - six placeholders, lines with"
echo "  varying word counts (compile-then-link style)"
echo "===================================================="
printf -- '-c a.c\n-c b.c\n-c c.c\n-o a.o b.o c.o\n' | $BIN /bin/echo gcc % % % % % %

echo
echo "===================================================="
echo "Test 3: Blank line (0 words) -> unused placeholders dropped"
echo "===================================================="
printf 'a.c\n\nb.c\n' | $BIN /bin/echo -c %

echo
echo "===================================================="
echo "Test 4: Line supplies more words than placeholders (warning)"
echo "===================================================="
printf 'a.c b.c\n' | $BIN /bin/echo -c %

echo
echo "===================================================="
echo "Test 5: Template with no '%' at all (should error)"
echo "===================================================="
$BIN /bin/echo hello < /dev/null || true

echo
echo "===================================================="
echo "Test 6: Template with 9 '%' (exceeds max of 8, should error)"
echo "===================================================="
$BIN /bin/echo % % % % % % % % % < /dev/null || true

echo
echo "===================================================="
echo "Test 7: Immediate EOF, no stdin lines (nothing should run)"
echo "===================================================="
$BIN /bin/echo -c % < /dev/null

echo
echo "All tests completed."
