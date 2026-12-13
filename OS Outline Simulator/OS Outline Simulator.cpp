
#include <iostream>
#include <string>
#include <vector>

#include "Common/ConsoleUI.h"
#include "Modules/CpuScheduling/CpuSchedulingModule.h"
#include "Modules/Deadlocks/DeadlocksModule.h"
#include "Modules/FileDiskManagement/FileDiskModule.h"
#include "Modules/Fundamentals/FundamentalsModule.h"
#include "Modules/LinuxLabs/LinuxLabsModule.h"
#include "Modules/MemoryManagement/MemoryModule.h"
#include "Modules/Synchronization/SynchronizationModule.h"
#include "Tests/SimulatorTests.h"

namespace {

void showCourseOutlineOverview() {
    osim::ui::clearScreen();
    osim::ui::printAppBanner();
    osim::ui::printSectionHeader("Course Outline Map (CSC-301 Theory + Lab)",
                                 "Main Menu > Course Outline Overview");

    const std::vector<std::string> headers = {"Module", "Syllabus Topics", "Mode"};
    const std::vector<std::vector<std::string>> rows = {
        {"1. OS Fundamentals", "W1-5: OS Org, Interrupts, DMA, PCB, IPC, Threads", "Theory + Demos"},
        {"2. CPU Scheduling", "W5-7: FCFS, SJF (+Burst), Priority, RR, MLQ/MLFQ", "Full Sim + Theory"},
        {"3. Synchronization", "W7-8: CS, Peterson, Semaphores, Producer-Consumer", "Demos + Theory"},
        {"4. Deadlocks", "W9-11: Coffman, RAG, Prevention, Banker's Algorithm", "Full Sim + Theory"},
        {"5. Memory & VM", "W11-13,16: Contiguous, Paging/TLB, FIFO/LRU/Opt", "Full Sim + Theory"},
        {"6. File & Disk I/O", "W14-15: Allocation, Free Space, Disk Scheduling", "Full Sim + Theory"},
        {"7. Linux Labs (WSL)", "Lab W1-15: fork, pipes, shm, msgq, sem, pthread", "Real WSL C/Bash"}
    };

    osim::ui::printTable(headers, rows);
    osim::ui::pauseForEnter();
}

} // namespace

int main(int argc, char** argv) {
    osim::ui::initConsole();

    if (argc > 1 && std::string(argv[1]) == "--test") {
        return osim::tests::runAllTests() ? 0 : 1;
    }

    const std::vector<osim::ui::MenuOption> mainOptions = {
        {"OS Fundamentals & Process Management", "MOD 1", osim::fundamentals::runMenu},
        {"CPU Scheduling Algorithms", "MOD 2", osim::cpu::runMenu},
        {"Process Synchronization", "MOD 3", osim::sync::runMenu},
        {"Deadlock Management", "MOD 4", osim::deadlock::runMenu},
        {"Memory Management & Virtual Memory", "MOD 5", osim::memory::runMenu},
        {"File Systems & Disk Management", "MOD 6", osim::filedisk::runMenu},
        {"Linux System Call Labs (WSL 2 Ubuntu)", "WSL", osim::linuxlabs::runMenu},
        {"Course Outline Overview (CSC-301 Map)", "INFO", showCourseOutlineOverview}
    };

    osim::ui::runMenuLoop("Main Menu - Select an OS Module",
                          "Main Menu",
                          mainOptions,
                          "Exit Simulator");

    osim::ui::printInfo("Exiting Operating System Simulator. Goodbye!");
    return 0;
}
