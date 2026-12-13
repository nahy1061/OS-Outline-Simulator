# OS Outline Simulator

Interactive, menu-driven C++17 console simulator built from the CSC-301 (Theory + Lab) syllabus. It covers the six syllabus modules (OS fundamentals, CPU scheduling, process synchronization, deadlock management, memory management/virtual memory, file systems/disk management) plus a Linux system-call lab hub that runs real programs in WSL 2 (Ubuntu).

## Features

- Polished console UI (banner, tables, status messages, breadcrumbs, back navigation).
- Strict line-based input validation (integers must be whole numbers; ranges are enforced; malformed input is rejected without crashing).
- Theory & ASCII diagram browser.
- Core simulations: FCFS, SJF/SRTF, priority, Round Robin, Banker's Algorithm (Safety + Resource Request), contiguous allocation (First/Best/Worst-Fit), paging + TLB, page replacement (FIFO/Optimal/LRU), file allocation (Contiguous/Linked/Indexed), free-space analysis (Bit Vector/Counting), disk I/O scheduling (FCFS/SSTF/SCAN/C-SCAN).
- Interactive demos: process state/PCB lifecycle, IPC, Peterson's Algorithm, bounded buffer (Producer-Consumer), Dining Philosophers, RAG cycle detection, segmentation/working-set thrashing.
- WSL 2 Ubuntu lab programs (fork, pipes/FIFO, SysV msg/shm, pthreads circular wait, SysV semaphores, file syscalls, dynamic memory, shell script).

## Project structure

```
OS Outline Simulator.sln
OS Outline Simulator/
  Common/          ConsoleUI, InputUtils, TheoryViewer
  Modules/
    Fundamentals/ CpuScheduling/ Synchronization/ Deadlocks/ MemoryManagement/ FileDiskManagement/ LinuxLabs/
  linux_labs/      WSL lab sources (C, shell script, Makefile)
  Tests/          Automated regression tests (run with --test)
  Docs/           USER_GUIDE
```

## Prerequisites

- Visual Studio 2022 (v143 toolset) or MSBuild from that installation.
- .NET Framework MSBuild (for command-line builds).
- WSL 2 with Ubuntu for the Linux lab programs (only needed to build/run those).

## Building

From Visual Studio 2022: open `OS Outline Simulator.sln`, select `Debug|x64` or `Release|x64`, and build.

From the command line (repo root):

```
msbuild "OS Outline Simulator.sln" /p:Configuration=Debug /p:Platform=x64
msbuild "OS Outline Simulator.sln" /p:Configuration=Release /p:Platform=x64
```

Use the full MSBuild path if `msbuild` is not on PATH:

```
"C:\Program Files\Microsoft Visual Studio\2022\Community\MSBuild\Current\Bin\amd64\MSBuild.exe" "OS Outline Simulator.sln" /p:Configuration=Debug /p:Platform=x64
```

## Running

```
x64\Debug\OS Outline Simulator.exe
x64\Release\OS Outline Simulator.exe
```

Run the automated self-tests (no interactive menu):

```
x64\Debug\OS Outline Simulator.exe --test
```

See `OS Outline Simulator/Docs/USER_GUIDE.md` for menu usage.

## Linux labs (WSL 2)

The Windows-side launcher (menu entry `[7] [WSL] Linux System Call Labs`) discovers `linux_labs/`, translates paths for WSL, checks the WSL toolchain, builds with `make`, and runs the labs. The labs can also be built/run from inside WSL:

```
wsl -d Ubuntu -- bash -lc "cd '/mnt/c/Users/nn/source/repos/OS Outline Simulator/OS Outline Simulator/linux_labs' && make && ./lab01_process_fork && ..."
```

## Phases

1. Project Setup — VS2022 project, C++17, modular folder structure, stubs.
2. Main Interface — ConsoleUI, InputUtils, TheoryViewer, menu navigation.
3. Core Simulations — CPU scheduling, Banker's Algorithm, contiguous allocation, paging/TLB, page replacement.
4. Theory & Demonstrations — theory content and interactive demos for all modules.
5. Linux Implementations — WSL 2 lab programs and the Windows WSL launcher.
6. Integration & Testing — automated test suite (`--test`), docs.
