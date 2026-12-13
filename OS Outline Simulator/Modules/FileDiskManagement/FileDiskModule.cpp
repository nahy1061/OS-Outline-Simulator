#include "Modules/FileDiskManagement/FileDiskModule.h"

#include <iomanip>
#include <iostream>
#include <sstream>
#include <vector>

#include "Common/ConsoleUI.h"
#include "Common/InputUtils.h"
#include "Common/TheoryViewer.h"
#include "Modules/FileDiskManagement/FileDiskAlgorithms.h"

namespace osim::filedisk {

namespace {

std::string fmtDouble(double v) {
    std::ostringstream oss;
    oss << std::fixed << std::setprecision(2) << v;
    return oss.str();
}

std::string joinInts(const std::vector<int>& vals, const std::string& sep = " -> ") {
    std::ostringstream oss;
    for (std::size_t i = 0; i < vals.size(); ++i) {
        if (i > 0) oss << sep;
        oss << vals[i];
    }
    return oss.str();
}

void renderFileAllocation(const FileAllocationResult& res) {
    std::cout << "\n" << ui::colorize(res.methodName, ui::Color::Cyan) << "\n";

    std::vector<std::vector<std::string>> rows;
    for (const auto& e : res.entries) {
        rows.push_back({
            e.name,
            std::to_string(e.blocksNeeded),
            e.allocated ? "Allocated" : "Failed",
            e.dataBlocks.empty() ? "-" : joinInts(e.dataBlocks, ", "),
            e.note
        });
    }
    ui::printTable({"File", "Size", "Status", "Blocks", "Metadata"}, rows, {false, true, false, false, false});

    std::cout << "\n" << ui::colorize("[Disk Block Map]", ui::Color::Yellow) << "\n  ";
    for (int i = 0; i < res.totalBlocks; ++i) {
        const std::string& label = res.diskMap[static_cast<std::size_t>(i)];
        std::cout << "[" << i << ":" << (label.empty() ? "-" : label) << "] ";
        if ((i + 1) % 8 == 0 && i + 1 < res.totalBlocks) {
            std::cout << "\n  ";
        }
    }
    std::cout << "\n  Free blocks remaining: " << res.freeBlocksRemaining << " / " << res.totalBlocks << "\n";
}

void runFileAllocationUI() {
    ui::clearScreen();
    ui::printSectionHeader("File Allocation Methods Simulator",
                           "Main Menu > Module 6 > File Allocation");

    const int totalBlocks = 24;
    const std::vector<int> preUsed = {0, 1, 5, 10, 15, 20};
    std::vector<FileRequest> files = {
        {"F1", 3},
        {"F2", 4},
        {"F3", 5},
        {"F4", 3}
    };

    std::cout << "  Disk: 24 blocks, pre-allocated system blocks: {0, 1, 5, 10, 15, 20}\n";
    bool usePreset = true;
    if (!input::readYesNo("Use preset files (F1:3, F2:4, F3:5, F4:3)? (y/n): ", usePreset)) {
        return;
    }
    if (!usePreset) {
        int count = 1;
        if (!input::readInt("Number of files (1-6): ", 1, 6, count)) return;
        files.clear();
        for (int i = 0; i < count; ++i) {
            std::string name;
            int sz = 1;
            if (!input::readNonEmptyString("  File " + std::to_string(i + 1) + " short name: ", name)) return;
            if (!input::readInt("  Blocks needed (1-16): ", 1, 16, sz)) return;
            files.push_back({name, sz});
        }
    }

    std::cout << "\nMethod:\n  [1] Contiguous\n  [2] Linked\n  [3] Indexed\n  [4] Compare All Three\n";
    int m = 4;
    if (!input::readInt("Choice (1-4): ", 1, 4, m)) return;

    if (m == 4) {
        renderFileAllocation(simulateFileAllocation(FileAllocMethod::Contiguous, totalBlocks, preUsed, files));
        renderFileAllocation(simulateFileAllocation(FileAllocMethod::Linked, totalBlocks, preUsed, files));
        renderFileAllocation(simulateFileAllocation(FileAllocMethod::Indexed, totalBlocks, preUsed, files));
    } else {
        const auto method = (m == 1) ? FileAllocMethod::Contiguous
                          : (m == 2) ? FileAllocMethod::Linked
                                     : FileAllocMethod::Indexed;
        renderFileAllocation(simulateFileAllocation(method, totalBlocks, preUsed, files));
    }
    ui::pauseForEnter();
}

void runFreeSpaceUI() {
    ui::clearScreen();
    ui::printSectionHeader("Free Space Management Visualizer",
                           "Main Menu > Module 6 > Free Space");

    int totalBlocks = 16;
    std::vector<int> used = {0, 1, 5, 6, 7, 11, 14};
    bool usePreset = true;
    if (!input::readYesNo("Use preset (16 blocks; used: 0,1,5,6,7,11,14)? (y/n): ", usePreset)) {
        return;
    }
    if (!usePreset) {
        if (!input::readInt("Total blocks (8-32): ", 8, 32, totalBlocks)) return;
        if (!input::readIntList("Enter used block IDs (0-" + std::to_string(totalBlocks - 1) + "): ",
                                0, totalBlocks - 1, 1, static_cast<std::size_t>(totalBlocks), used)) {
            return;
        }
    }

    const auto rep = analyzeFreeSpace(totalBlocks, used, 3);
    std::cout << "\n  Free Block IDs: " << (rep.freeBlocks.empty() ? "(none)" : joinInts(rep.freeBlocks, ", ")) << "\n\n";
    std::cout << ui::colorize("[1] Bit Vector (1=Free, 0=Used):", ui::Color::Yellow) << "\n  " << rep.bitVector << "\n\n";
    std::cout << ui::colorize("[2] Linked Free List:", ui::Color::Yellow) << "\n  Head -> "
              << (rep.freeBlocks.empty() ? "NULL" : joinInts(rep.freeBlocks, " -> ") + " -> NULL") << "\n\n";

    std::cout << ui::colorize("[3] Grouping (Index block holds free block addresses):", ui::Color::Yellow) << "\n";
    for (const auto& grp : rep.groups) {
        std::cout << "  Block " << grp.first << " holds -> [" << joinInts(grp.second, ", ") << "]\n";
    }

    std::cout << "\n" << ui::colorize("[4] Counting (Start Block, Contiguous Free Count):", ui::Color::Yellow) << "\n  ";
    for (const auto& run : rep.countingRuns) {
        std::cout << "(" << run.first << ", len=" << run.second << ") ";
    }
    std::cout << "\n";
    ui::pauseForEnter();
}

void renderDiskResult(const DiskSchedulingResult& res) {
    std::cout << "\n" << ui::colorize(res.algorithmName, ui::Color::Cyan) << "\n";
    std::cout << "  Head Sequence       : " << joinInts(res.visitSequence) << "\n";
    std::cout << "  Total Head Movement : " << res.totalHeadMovement << " cylinders\n";
    std::cout << "  Average Seek Length : " << fmtDouble(res.avgSeekLength) << " cylinders\n";
}

void runDiskSchedulingUI() {
    ui::clearScreen();
    ui::printSectionHeader("Disk I/O Scheduling Simulator",
                           "Main Menu > Module 6 > Disk Scheduling");

    int maxCyl = 199;
    int head = 53;
    std::vector<int> reqs = {98, 183, 37, 122, 14, 124, 65, 67};
    bool usePreset = true;
    if (!input::readYesNo("Use textbook preset (0..199, head=53, queue: 98 183 37 122 14 124 65 67)? (y/n): ",
                          usePreset)) {
        return;
    }
    if (!usePreset) {
        if (!input::readInt("Max cylinder index (e.g. 199): ", 10, 10000, maxCyl)) return;
        if (!input::readInt("Initial head position (0-" + std::to_string(maxCyl) + "): ", 0, maxCyl, head)) return;
        if (!input::readIntList("Request cylinders (1-20 integers): ", 0, maxCyl, 1, 20, reqs)) return;
    }

    std::cout << "\nInitial Direction (for SCAN/C-SCAN):\n  [1] Moving Up (toward " << maxCyl
              << ")\n  [2] Moving Down (toward 0)\n";
    int dir = 1;
    if (!input::readInt("Choice (1-2): ", 1, 2, dir)) return;
    const bool moveUp = (dir == 1);

    std::cout << "\nAlgorithm:\n  [1] FCFS\n  [2] SSTF\n  [3] SCAN\n  [4] C-SCAN\n  [5] Compare All Four\n";
    int algo = 5;
    if (!input::readInt("Choice (1-5): ", 1, 5, algo)) return;

    if (algo == 5) {
        const std::vector<DiskSchedulingResult> results = {
            simulateDiskScheduling(DiskSchedAlgo::FCFS, head, maxCyl, moveUp, reqs),
            simulateDiskScheduling(DiskSchedAlgo::SSTF, head, maxCyl, moveUp, reqs),
            simulateDiskScheduling(DiskSchedAlgo::SCAN, head, maxCyl, moveUp, reqs),
            simulateDiskScheduling(DiskSchedAlgo::CSCAN, head, maxCyl, moveUp, reqs)
        };
        for (const auto& r : results) {
            renderDiskResult(r);
        }
        std::vector<std::vector<std::string>> rows;
        for (const auto& r : results) {
            rows.push_back({r.algorithmName, std::to_string(r.totalHeadMovement), fmtDouble(r.avgSeekLength)});
        }
        std::cout << "\n";
        ui::printTable({"Algorithm", "Total Seek (cyl)", "Avg Seek"}, rows, {false, true, true});
    } else {
        const auto sel = (algo == 1) ? DiskSchedAlgo::FCFS
                       : (algo == 2) ? DiskSchedAlgo::SSTF
                       : (algo == 3) ? DiskSchedAlgo::SCAN
                                     : DiskSchedAlgo::CSCAN;
        renderDiskResult(simulateDiskScheduling(sel, head, maxCyl, moveUp, reqs));
    }
    ui::pauseForEnter();
}

void runDirectoryInodeDemo() {
    ui::clearScreen();
    ui::printSectionHeader("Directory Structures & Inode/FAT Lookup Demo",
                           "Main Menu > Module 6 > Directory & Inodes");

    std::cout << ui::colorize("[1] Directory Organization Evolution", ui::Color::Yellow) << "\n";
    std::cout << "  Single-Level : [root] -> fileA, fileB, fileC (name collisions across users)\n";
    std::cout << "  Two-Level    : [root] -> /user1/notes.txt, /user2/notes.txt (isolated MFD/UFD)\n";
    std::cout << "  Tree-Struct  : [root] -> /home/ali/os/outline.pdf, /var/log/syslog (arbitrary depth)\n\n";

    std::cout << ui::colorize("[2] Simulated Tree Directory + Inode Table", ui::Color::Yellow) << "\n";
    ui::printTable(
        {"Path", "Inode #", "Mode", "Size (B)", "Direct Blocks", "Single Indirect"},
        {
            {"/bin/sh", "102", "rwxr-xr-x", "4096", "12, 13, 14, 15", "None"},
            {"/home/student/os.c", "205", "rw-r--r--", "1536", "41, 42", "None"},
            {"/var/data/video.bin", "319", "rw-r-----", "24576", "60..71 (12 blks)", "Blk 72 -> [73..84]"}
        });

    std::cout << "\n" << ui::colorize("[3] Equivalent FAT Chain Example (for /home/student/os.c)", ui::Color::Yellow) << "\n";
    std::cout << "  Directory entry: 'os.c' -> Start Block = 41\n";
    std::cout << "  FAT[41] = 42  -->  FAT[42] = EOF (-1)\n";
    ui::pauseForEnter();
}

void runFileDiskTheory() {
    const std::vector<theory::TheoryTopic> topics = {
        {
            "File System Structure, Partitions & Mounting",
            "Theory Week 14 | Ch. 11",
            "A file system organizes persistent storage through layered abstractions: Application -> Logical File System "
            "-> File-Organization Module -> Basic File System -> I/O Control -> Devices.",
            {
                "On-disk structures: Boot Control Block, Volume Control Block (superblock), Directory Structure, and FCB/Inode.",
                "In-memory structures: Mount Table, Directory Cache, System-wide & Per-process Open-File Tables.",
                "Mounting attaches an external file system partition onto a mount point directory in the unified namespace."
            },
            "Mounting /dev/sdb1 onto /mnt/usb makes files on the USB partition accessible under /mnt/usb.",
            "  [Logical FS (FCB/Inode)] -> [File Org (Block Map)] -> [Basic FS] -> [Device Driver]"
        },
        {
            "Allocation Methods (Contiguous, Linked, FAT, Indexed/Inodes) & Free Space",
            "Theory Week 14-15 | Ch. 11",
            "Disk space allocation determines how file logical blocks map to physical disk sectors.",
            {
                "Contiguous: Fast sequential & direct access; suffers external fragmentation and file growth issues.",
                "Linked / FAT: Eliminates external fragmentation; poor random access unless FAT table is cached in RAM.",
                "Indexed (Inodes): Direct + indirect pointers balance small-file speed with large-file scalability.",
                "Free Space Tracking: Bit Vector (compact, fast bit-scan), Linked List, Grouping, and Counting."
            },
            "Unix ext/UFS inodes store 12 direct pointers plus single, double, and triple indirect block pointers.",
            "  Inode -> [12 Direct] | [Single Indirect]->[Ptrs] | [Double Indirect]->[Ptrs]->[Ptrs]"
        },
        {
            "Efficiency, Reliability, File Sharing, Disk I/O, Caching & Spooling",
            "Theory Week 15 | Ch. 11 & 13 (Tanenbaum)",
            "File systems balance throughput and consistency while secondary-storage I/O policies minimize mechanical seek overhead.",
            {
                "Efficiency & Reliability: Disk block caching (buffer cache), read-ahead, consistency checking (fsck), and journaling.",
                "File Sharing (Tanenbaum): Hard links (shared inode reference count) vs Symbolic links (path-name pointer).",
                "Disk Scheduling: FCFS, SSTF, SCAN (Elevator), C-SCAN reduce seek time.",
                "Spooling: Buffers output for slow non-sharable devices (e.g., printers) onto disk queues so jobs proceed immediately."
            },
            "A print spooler queues multiple users' print files on disk and feeds the printer sequentially in the background.",
            "  [Process] --write--> [Buffer Cache / Spool Disk] --async--> [Disk / Printer]"
        }
    };
    theory::runTheoryBrowser("Module 6: File Systems & Disk Management",
                             "Main Menu > Module 6 > Theory",
                             topics);
}

} // namespace

void runMenu() {
    const std::vector<ui::MenuOption> options = {
        {"File Allocation Methods: Contiguous, Linked, Indexed", "SIM", runFileAllocationUI},
        {"Free Space Management Visualizer", "SIM", runFreeSpaceUI},
        {"Disk I/O Scheduling: FCFS, SSTF, SCAN, C-SCAN", "SIM", runDiskSchedulingUI},
        {"Directory Structures & Inode/FAT Demo", "DEMO", runDirectoryInodeDemo},
        {"Explore Theory & Diagrams (Weeks 14-15)", "THEORY", runFileDiskTheory}
    };
    osim::ui::runMenuLoop("Module 6: File Systems & Disk Management",
                          "Main Menu > Module 6",
                          options);
}

} // namespace osim::filedisk
