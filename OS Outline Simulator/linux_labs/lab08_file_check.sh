#!/usr/bin/env bash
# Lab 08 (Week 9): Check whether each argument is a file or directory;
# if a regular file, report the number of lines present in it.

if [ "$#" -eq 0 ]; then
    echo "No arguments supplied; running sample check on current folder & lab01_process_fork.c"
    set -- "." "lab01_process_fork.c" "Makefile"
fi

for target in "$@"; do
    if [ -d "$target" ]; then
        echo "[DIR ] $target is a directory"
    elif [ -f "$target" ]; then
        lines=$(wc -l < "$target")
        echo "[FILE] $target is a regular file (${lines} lines)"
    else
        echo "[MISS] $target does not exist"
    fi
done
