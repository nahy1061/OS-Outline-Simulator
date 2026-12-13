#include "Modules/LinuxLabs/LinuxLabsModule.h"

#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

#include "Common/ConsoleUI.h"
#include "Common/InputUtils.h"

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

namespace osim::linuxlabs {

namespace {

namespace fs = std::filesystem;

struct LinuxLabItem {
    std::string title;
    std::string weekRef;
    std::string sourceFile;
    std::string runTarget; // binary name or bash script
    bool isShellScript = false;
};

const std::vector<LinuxLabItem>& getLabs() {
    static const std::vector<LinuxLabItem> kLabs = {
        {"Process Creation: fork, getpid, getppid, wait, sleep", "Lab W3",
         "lab01_process_fork.c", "./lab01_process_fork", false},
        {"Pipes: Unnamed pipe() & Named FIFO mkfifo()", "Lab W7",
         "lab02_pipes_fifo.c", "./lab02_pipes_fifo", false},
        {"SysV IPC: ftok, msgget/msgsnd/msgrcv & shmget/shmat", "Lab W4,13,14",
         "lab03_sysv_msg_shm.c", "./lab03_sysv_msg_shm", false},
        {"POSIX Threads (pthread) & Circular-Wait Deadlock", "Lab W5,10",
         "lab04_pthreads_deadlock.c", "./lab04_pthreads_deadlock", false},
        {"SysV Semaphores (semget/semctl/semop) Bounded Buffer", "Lab W8",
         "lab05_sysv_semaphores.c", "./lab05_sysv_semaphores", false},
        {"POSIX File Syscalls: open, read, write, lseek, close", "Lab W7,15",
         "lab06_file_syscalls.c", "./lab06_file_syscalls", false},
        {"Dynamic Memory: malloc, calloc, realloc, free", "Lab W11-12",
         "lab07_dynamic_memory.c", "./lab07_dynamic_memory", false},
        {"Shell Script: File/Dir Type & Line Count Checker", "Lab W9",
         "lab08_file_check.sh", "bash lab08_file_check.sh", true}
    };
    return kLabs;
}

fs::path findLinuxLabsDir() {
    std::vector<fs::path> roots;
    std::error_code ec;
    roots.push_back(fs::current_path(ec));

#ifdef _WIN32
    char exePath[MAX_PATH] = {0};
    if (GetModuleFileNameA(nullptr, exePath, MAX_PATH) > 0) {
        roots.push_back(fs::path(exePath).parent_path());
    }
#endif

    for (const auto& start : roots) {
        fs::path cur = start;
        for (int depth = 0; depth < 5 && !cur.empty(); ++depth) {
            const fs::path direct = cur / "linux_labs";
            if (fs::exists(direct / "Makefile", ec)) {
                return fs::canonical(direct, ec);
            }
            const fs::path nested = cur / "OS Outline Simulator" / "linux_labs";
            if (fs::exists(nested / "Makefile", ec)) {
                return fs::canonical(nested, ec);
            }
            cur = cur.parent_path();
        }
    }
    return {};
}

std::string toWslPath(const fs::path& winPath) {
    std::string s = winPath.generic_string();
    if (s.size() >= 2 && s[1] == ':' && std::isalpha(static_cast<unsigned char>(s[0]))) {
        const char drive = static_cast<char>(std::tolower(static_cast<unsigned char>(s[0])));
        return std::string("/mnt/") + drive + s.substr(2);
    }
    return s;
}

std::string shellSingleQuote(const std::string& text) {
    std::string out = "'";
    for (char ch : text) {
        if (ch == '\'') {
            out += "'\\''";
        } else {
            out += ch;
        }
    }
    out += "'";
    return out;
}

int runWslCommand(const std::string& bashCmd) {
    std::cout << std::flush;
    const std::string fullCmd = "wsl -d Ubuntu -- bash -lc \"" + bashCmd + "\"";
    return std::system(fullCmd.c_str());
}

void printWslTroubleshootingHint() {
    ui::printWarning("WSL command did not succeed.");
    std::cout << "  Common causes & fixes:\n"
              << "  1) Low free host RAM (HCS ERROR_NO_SYSTEM_RESOURCES): Close heavy apps or set\n"
              << "     [wsl2]\\nmemory=1GB in %USERPROFILE%\\.wslconfig, then run 'wsl --shutdown'.\n"
              << "  2) Missing gcc/make in Ubuntu: run 'sudo apt update && sudo apt install build-essential'.\n";
}

void viewLabSource() {
    const fs::path dir = findLinuxLabsDir();
    if (dir.empty()) {
        ui::printError("Could not locate 'linux_labs' directory.");
        ui::pauseForEnter();
        return;
    }

    const auto& labs = getLabs();
    ui::clearScreen();
    ui::printSectionHeader("View Linux Lab Source Code", "Main Menu > Linux Labs > View Source");
    for (std::size_t i = 0; i < labs.size(); ++i) {
        std::cout << "  [" << (i + 1) << "] " << labs[i].sourceFile << " (" << labs[i].weekRef << ")\n";
    }
    std::cout << "  [0] Back\n";

    int choice = 0;
    if (!input::readInt("Select file (0-" + std::to_string(labs.size()) + "): ",
                        0, static_cast<int>(labs.size()), choice) || choice == 0) {
        return;
    }

    const fs::path filePath = dir / labs[static_cast<std::size_t>(choice - 1)].sourceFile;
    std::ifstream in(filePath);
    if (!in) {
        ui::printError("Failed to open " + filePath.string());
        ui::pauseForEnter();
        return;
    }

    ui::clearScreen();
    ui::printSectionHeader(labs[static_cast<std::size_t>(choice - 1)].sourceFile,
                           "Main Menu > Linux Labs > Source");
    std::string line;
    int lineNo = 1;
    while (std::getline(in, line)) {
        std::cout << "  " << lineNo++ << " | " << line << "\n";
    }
    ui::pauseForEnter();
}

void checkWslEnvironment() {
    ui::clearScreen();
    ui::printSectionHeader("WSL 2 Ubuntu Toolchain Check", "Main Menu > Linux Labs > Check WSL");

    const fs::path dir = findLinuxLabsDir();
    std::cout << "  Windows linux_labs path : " << (dir.empty() ? "(not found)" : dir.string()) << "\n";
    if (!dir.empty()) {
        std::cout << "  WSL translated path     : " << toWslPath(dir) << "\n";
    }
    std::cout << "\nChecking installed WSL distributions...\n" << std::flush;
    std::system("wsl --list --verbose");

    std::cout << "\nChecking gcc & make inside WSL Ubuntu...\n";
    const int rc = runWslCommand("gcc --version | head -n 1 && make --version | head -n 1");
    if (rc == 0) {
        ui::printSuccess("WSL 2 Ubuntu gcc/make toolchain is ready.");
    } else {
        printWslTroubleshootingHint();
    }
    ui::pauseForEnter();
}

void compileLabsInWsl() {
    ui::clearScreen();
    ui::printSectionHeader("Compile All Linux Labs (WSL Make)", "Main Menu > Linux Labs > Compile");

    const fs::path dir = findLinuxLabsDir();
    if (dir.empty()) {
        ui::printError("Could not locate 'linux_labs' directory.");
        ui::pauseForEnter();
        return;
    }

    const std::string wslDir = shellSingleQuote(toWslPath(dir));
    const int rc = runWslCommand("cd " + wslDir + " && make");
    if (rc == 0) {
        ui::printSuccess("All Linux lab programs compiled cleanly in WSL Ubuntu.");
    } else {
        printWslTroubleshootingHint();
    }
    ui::pauseForEnter();
}

void runLabInWsl() {
    const fs::path dir = findLinuxLabsDir();
    if (dir.empty()) {
        ui::printError("Could not locate 'linux_labs' directory.");
        ui::pauseForEnter();
        return;
    }

    const auto& labs = getLabs();
    ui::clearScreen();
    ui::printSectionHeader("Run Linux Lab in WSL 2 Ubuntu", "Main Menu > Linux Labs > Run Lab");

    std::vector<std::vector<std::string>> rows;
    for (std::size_t i = 0; i < labs.size(); ++i) {
        rows.push_back({std::to_string(i + 1), labs[i].weekRef, labs[i].title, labs[i].sourceFile});
    }
    ui::printTable({"#", "Lab", "Topic", "File"}, rows);

    int choice = 0;
    if (!input::readInt("Select lab to run (0=Back, 1-" + std::to_string(labs.size()) + "): ",
                        0, static_cast<int>(labs.size()), choice) || choice == 0) {
        return;
    }

    const auto& lab = labs[static_cast<std::size_t>(choice - 1)];
    const std::string wslDir = shellSingleQuote(toWslPath(dir));
    std::string cmd = "cd " + wslDir + " && ";
    if (!lab.isShellScript) {
        cmd += "make -s " + lab.runTarget.substr(2) + " && " + lab.runTarget;
    } else {
        cmd += lab.runTarget;
    }

    std::cout << "\nExecuting inside WSL 2 Ubuntu...\n";
    ui::printDivider('-', 76);
    const int rc = runWslCommand(cmd);
    ui::printDivider('-', 76);
    if (rc == 0) {
        ui::printSuccess("Lab finished with exit code 0.");
    } else {
        printWslTroubleshootingHint();
    }
    ui::pauseForEnter();
}

} // namespace

void runMenu() {
    const std::vector<ui::MenuOption> options = {
        {"View Linux Lab Source Code (lab01..lab08)", "VIEW", viewLabSource},
        {"Check WSL 2 Ubuntu & gcc/make Toolchain", "WSL", checkWslEnvironment},
        {"Compile All Linux Labs via WSL (make)", "WSL", compileLabsInWsl},
        {"Run a Linux Lab Program in WSL 2 Ubuntu", "WSL", runLabInWsl}
    };
    ui::runMenuLoop("Linux System Call Labs (WSL 2 Ubuntu)",
                    "Main Menu > Linux Labs",
                    options);
}

} // namespace osim::linuxlabs
