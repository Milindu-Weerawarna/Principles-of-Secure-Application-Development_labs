#!/bin/bash
# CS3480 Lab 1 - Part 1
# test_lab1p1.sh
#
# Simple test driver for lab1p1. Builds the program (if needed) and
# runs it against a handful of interesting inputs: the example from
# the assignment sheet, empty sub-commands, a bad executable path,
# and a sub-command with more than 8 words.
#
# Usage:
#   chmod +x test_lab1p1.sh
#   ./test_lab1p1.sh

set -e

BIN=./lab1p1

if [ ! -x "$BIN" ]; then
    echo "Building lab1p1..."
    gcc -Wall -Wextra -o lab1p1 lab1p1.c
fi

echo "===================================================="
echo "Test 1: Assignment example"
echo "===================================================="
$BIN /bin/echo Linux is cool + /bin/echo But I am sleepy + \
     /bin/echo Going to sleep now + /bin/sleep 5 + /bin/echo Now I am awake

echo
echo "===================================================="
echo "Test 2: Empty sub-command (two consecutive '+')"
echo "===================================================="
$BIN /bin/echo hi + + /bin/echo bye

echo
echo "===================================================="
echo "Test 3: Leading '+' (empty first sub-command)"
echo "===================================================="
$BIN + /bin/echo after-empty

echo
echo "===================================================="
echo "Test 4: Trailing '+' (empty last sub-command)"
echo "===================================================="
$BIN /bin/echo before-empty +

echo
echo "===================================================="
echo "Test 5: Non-existent executable (error handling)"
echo "===================================================="
$BIN /bin/doesnotexist foo || true

echo
echo "===================================================="
echo "Test 6: Sub-command with more than 8 words"
echo "===================================================="
$BIN /bin/echo one two three four five six seven eight nine ten

echo
echo "===================================================="
echo "Test 7: Only a single command, no '+'"
echo "===================================================="
$BIN /bin/echo just-one-command

echo
echo "All tests completed."
