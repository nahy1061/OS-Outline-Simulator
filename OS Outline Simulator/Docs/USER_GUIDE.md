# User Guide

## Starting the simulator

Build the solution (see README.md), then run the executable:

```
x64\Debug\OS Outline Simulator.exe
```

The main menu lists the six syllabus modules, the WSL Linux labs hub, and an info entry.

## Main menu

- Choose a module (1-6) to open its submenu, `8` for the course outline overview, or `0` to exit.
- Invalid input (non-integer, out of range) is rejected with a message; the menu is shown again.

## Module submenus

Each module submenu lists its simulations (`[SIM]`), interactive demos (`[DEMO]`), and theory (`[THEORY]`) entries, plus `0` to go back to the previous menu. Simulations read numbers from stdin and reject malformed input or out-of-range values.

## Theory browser

Select `THEORY` entries to browse definitions, key points, examples, and ASCII diagrams with Next/Previous navigation.

## Self-tests

Run the automated regression suite instead of the interactive menu:

```
x64\Debug\OS Outline Simulator.exe --test
```

It covers CPU scheduling algorithms and metrics, Banker's Algorithm (Safety + Resource Request), contiguous allocation, paging/TLB, page replacement (FIFO/Optimal/LRU), file allocation, free space, and disk scheduling. All tests must pass for exit code 0.

## Linux labs (WSL 2)

Choose the WSL menu entry to discover `linux_labs/`, check the WSL toolchain, build with `make`, and run the labs. The labs can also be run from a WSL shell (see README.md).

## Exit

Choose `0` at any menu to exit the simulator.
