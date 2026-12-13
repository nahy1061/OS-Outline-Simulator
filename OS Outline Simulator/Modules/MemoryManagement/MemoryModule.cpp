#include "Modules/MemoryManagement/MemoryModule.h"

#include <iomanip>
#include <iostream>
#include <sstream>
#include <vector>

#include "Common/ConsoleUI.h"
#include "Common/InputUtils.h"
#include "Common/TheoryViewer.h"
#include "Modules/MemoryManagement/MemoryAlgorithms.h"

namespace osim::memory {

namespace {

std::string fmtDouble(double val) {
    std::ostringstream oss;
    oss << std::fixed << std::setprecision(2) << val;
    return oss.str();
}

void renderContiguousResult(const ContiguousAllocationResult& res) {
    std::cout << "\n" << ui::colorize(res.strategyName, ui::Color::Cyan) << "\n";

    std::vector<std::vector<std::string>> rows;
    for (const auto& o : res.outcomes) {
        rows.push_back({
            "P" + std::to_string(o.processIndex),
            std::to_string(o.processSize),
            o.allocated ? ("Block " + std::to_string(o.partitionId) +
                           " (" + std::to_string(o.originalBlockSize) + ")")
                        : "Not Allocated",
            res.fixedPartitions ? (o.allocated ? std::to_string(o.internalFragmentation) : "-") : "0"
        });
    }
    ui::printTable({"Process", "Size", "Allocated To", "Internal Frag"},
                   rows, {false, true, false, true});

    std::cout << "\n" << ui::colorize("[Final Memory Map]", ui::Color::Yellow) << "\n  ";
    for (const auto& seg : res.memoryMap) {
        std::cout << "[" << seg.label << "]";
    }
    std::cout << "\n\n";

    std::cout << "  Total Memory          : " << res.totalMemory << "\n";
    std::cout << "  Total Allocated       : " << res.totalAllocated << "\n";
    if (res.fixedPartitions) {
        std::cout << "  Internal Fragmentation: " << res.totalInternalFrag << "\n";
    }
    std::cout << "  Total Free Holes      : " << res.totalFree
              << (res.unallocatedCount > 0 ? " (External Fragmentation prevented full fit)" : "")
              << "\n";
}

void runContiguousAllocatorUI() {
    ui::clearScreen();
    ui::printSectionHeader("Contiguous Memory Allocation", "Main Menu > Module 5 > Contiguous");

    std::cout << "  [1] Use Textbook Preset (Blocks: 100 500 200 300 600 | Procs: 212 417 112 426)\n";
    std::cout << "  [2] Enter Custom Blocks and Processes\n";
    int mode = 1;
    if (!input::readInt("Select mode (1-2): ", 1, 2, mode)) {
        return;
    }

    std::vector<int> blocks = {100, 500, 200, 300, 600};
    std::vector<int> procs = {212, 417, 112, 426};
    if (mode == 2) {
        if (!input::readIntList("Enter memory block sizes (1-12 integers): ", 1, 100000, 1, 12, blocks)) {
            return;
        }
        if (!input::readIntList("Enter process sizes (1-12 integers): ", 1, 100000, 1, 12, procs)) {
            return;
        }
    }

    std::cout << "\nPartitioning Model:\n  [1] Variable Partitions (Dynamic splitting)\n  [2] Fixed Partitions (One process per block)\n";
    int pModel = 1;
    if (!input::readInt("Choice (1-2): ", 1, 2, pModel)) {
        return;
    }
    const bool fixed = (pModel == 2);

    std::cout << "\nAllocation Strategy:\n  [1] First-Fit\n  [2] Best-Fit\n  [3] Worst-Fit\n  [4] Compare All Three\n";
    int fitChoice = 4;
    if (!input::readInt("Choice (1-4): ", 1, 4, fitChoice)) {
        return;
    }

    if (fitChoice == 4) {
        renderContiguousResult(simulateContiguousAllocation(blocks, procs, AllocationFit::FirstFit, fixed));
        renderContiguousResult(simulateContiguousAllocation(blocks, procs, AllocationFit::BestFit, fixed));
        renderContiguousResult(simulateContiguousAllocation(blocks, procs, AllocationFit::WorstFit, fixed));
    } else {
        const AllocationFit fit = (fitChoice == 1) ? AllocationFit::FirstFit
                                : (fitChoice == 2) ? AllocationFit::BestFit
                                                   : AllocationFit::WorstFit;
        renderContiguousResult(simulateContiguousAllocation(blocks, procs, fit, fixed));
    }

    ui::pauseForEnter();
}

void runPagingTranslatorUI() {
    ui::clearScreen();
    ui::printSectionHeader("Paging & TLB Address Translation", "Main Menu > Module 5 > Paging & TLB");

    std::cout << "  [1] Use Preset (Page Size=1024B, 4 Pages -> Frames [5, 2, -1, 7])\n";
    std::cout << "  [2] Enter Custom Page Table\n";
    int mode = 1;
    if (!input::readInt("Select mode (1-2): ", 1, 2, mode)) {
        return;
    }

    int pageSize = 1024;
    std::vector<int> pageTable = {5, 2, -1, 7};
    if (mode == 2) {
        if (!input::readInt("Enter Page Size in bytes (16-65536): ", 16, 65536, pageSize)) {
            return;
        }
        int numPages = 4;
        if (!input::readInt("Number of pages in process (1-16): ", 1, 16, numPages)) {
            return;
        }
        if (!input::readIntList("Enter frame mapping for pages 0.." + std::to_string(numPages - 1) +
                                " (-1 for invalid/not in RAM): ",
                                -1, 1024, static_cast<std::size_t>(numPages),
                                static_cast<std::size_t>(numPages), pageTable)) {
            return;
        }
    }

    std::vector<std::vector<std::string>> ptRows;
    for (std::size_t p = 0; p < pageTable.size(); ++p) {
        ptRows.push_back({
            std::to_string(p),
            pageTable[p] >= 0 ? std::to_string(pageTable[p]) : "Fault (-)",
            pageTable[p] >= 0 ? "Valid (1)" : "Invalid (0)"
        });
    }
    ui::printTable({"Page #", "Frame #", "Valid Bit"}, ptRows, {true, true, false});

    int logicalAddr = 0;
    if (!input::readInt("\nEnter Logical Address to translate (0-" +
                        std::to_string(static_cast<int>(pageTable.size()) * pageSize + pageSize - 1) + "): ",
                        0, 2000000, logicalAddr)) {
        return;
    }

    const auto tr = translateLogicalAddress(pageSize, pageTable, logicalAddr);
    std::cout << "\n  Page Number (p = addr / pageSize) : " << tr.pageNumber << "\n";
    std::cout << "  Offset      (d = addr % pageSize) : " << tr.offset << "\n";
    if (tr.valid) {
        ui::printSuccess("Physical Address = (" + std::to_string(tr.frameNumber) + " * " +
                         std::to_string(pageSize) + ") + " + std::to_string(tr.offset) +
                         " = " + std::to_string(tr.physicalAddress));
    } else {
        ui::printError(tr.message);
    }

    bool calcEat = false;
    if (input::readYesNo("\nCalculate TLB Effective Access Time (EAT)? (y/n): ", calcEat) && calcEat) {
        double hitRatio = 0.80;
        double tlbTime = 20.0;
        double memTime = 100.0;
        if (input::readDouble("TLB Hit Ratio (0.0 - 1.0, e.g. 0.80): ", 0.0, 1.0, hitRatio) &&
            input::readDouble("TLB Lookup Time (ns, e.g. 20): ", 0.0, 10000.0, tlbTime) &&
            input::readDouble("Main Memory Access Time (ns, e.g. 100): ", 1.0, 100000.0, memTime)) {
            const double eat = calculateEffectiveAccessTime(hitRatio, tlbTime, memTime);
            ui::printInfo("Effective Access Time (EAT) = " + fmtDouble(eat) + " ns");
        }
    }

    ui::pauseForEnter();
}

void renderPageReplacement(const PageReplacementResult& res) {
    std::cout << "\n" << ui::colorize(res.algorithmName, ui::Color::Cyan) << "\n";

    std::vector<std::string> headers = {"Step", "Ref"};
    for (int f = 0; f < res.frameCount; ++f) {
        headers.push_back("F" + std::to_string(f + 1));
    }
    headers.push_back("Status");
    headers.push_back("Evicted");

    std::vector<std::vector<std::string>> rows;
    rows.reserve(res.steps.size());
    for (std::size_t i = 0; i < res.steps.size(); ++i) {
        const auto& s = res.steps[i];
        std::vector<std::string> row = {std::to_string(i + 1), std::to_string(s.page)};
        for (int val : s.frames) {
            row.push_back(val >= 0 ? std::to_string(val) : "-");
        }
        row.push_back(s.isFault ? "FAULT (*)" : "HIT");
        row.push_back(s.replacedPage >= 0 ? std::to_string(s.replacedPage) : "-");
        rows.push_back(std::move(row));
    }
    ui::printTable(headers, rows);

    std::cout << "  Total References : " << res.referenceString.size() << "\n";
    std::cout << "  Page Faults      : " << res.totalFaults
              << " (" << fmtDouble(res.faultRate) << "%)\n";
    std::cout << "  Page Hits        : " << res.totalHits
              << " (" << fmtDouble(res.hitRate) << "%)\n";
}

void runPageReplacementUI() {
    ui::clearScreen();
    ui::printSectionHeader("Page Replacement Simulator", "Main Menu > Module 5 > Page Replacement");

    std::cout << "  [1] Use Textbook Preset (3 Frames | 7 0 1 2 0 3 0 4 2 3 0 3 2 1 2 0 1 7 0 1)\n";
    std::cout << "  [2] Enter Custom Frame Count & Reference String\n";
    int mode = 1;
    if (!input::readInt("Select mode (1-2): ", 1, 2, mode)) {
        return;
    }

    int frames = 3;
    std::vector<int> refs = {7, 0, 1, 2, 0, 3, 0, 4, 2, 3, 0, 3, 2, 1, 2, 0, 1, 7, 0, 1};
    if (mode == 2) {
        if (!input::readInt("Number of physical frames (1-10): ", 1, 10, frames)) {
            return;
        }
        if (!input::readIntList("Enter page reference string (1-30 integers, 0-99): ",
                                0, 99, 1, 30, refs)) {
            return;
        }
    }

    std::cout << "\nAlgorithm:\n  [1] FIFO\n  [2] Optimal\n  [3] LRU\n  [4] Compare All Three\n";
    int algo = 4;
    if (!input::readInt("Choice (1-4): ", 1, 4, algo)) {
        return;
    }

    if (algo == 4) {
        const auto fifo = simulatePageReplacement(PageReplacementAlgo::FIFO, frames, refs);
        const auto opt = simulatePageReplacement(PageReplacementAlgo::Optimal, frames, refs);
        const auto lru = simulatePageReplacement(PageReplacementAlgo::LRU, frames, refs);
        renderPageReplacement(fifo);
        renderPageReplacement(opt);
        renderPageReplacement(lru);

        std::cout << "\n" << ui::colorize("[Comparison Summary]", ui::Color::Yellow) << "\n";
        ui::printTable(
            {"Algorithm", "Faults", "Hits", "Fault Rate"},
            {
                {fifo.algorithmName, std::to_string(fifo.totalFaults), std::to_string(fifo.totalHits), fmtDouble(fifo.faultRate) + "%"},
                {opt.algorithmName,  std::to_string(opt.totalFaults),  std::to_string(opt.totalHits),  fmtDouble(opt.faultRate) + "%"},
                {lru.algorithmName,  std::to_string(lru.totalFaults),  std::to_string(lru.totalHits),  fmtDouble(lru.faultRate) + "%"}
            },
            {false, true, true, true});
    } else {
        const PageReplacementAlgo sel = (algo == 1) ? PageReplacementAlgo::FIFO
                                      : (algo == 2) ? PageReplacementAlgo::Optimal
                                                    : PageReplacementAlgo::LRU;
        renderPageReplacement(simulatePageReplacement(sel, frames, refs));
    }

    ui::pauseForEnter();
}

void runSegmentationAndThrashingDemo() {
    ui::clearScreen();
    ui::printSectionHeader("Segmentation & Thrashing Demo",
                           "Main Menu > Module 5 > Segmentation & Thrashing");

    std::cout << "  [1] Segmentation Address Translation (Base + Limit Check)\n";
    std::cout << "  [2] Thrashing & Working-Set Window (Delta) Demo\n";
    int choice = 1;
    if (!input::readInt("Choice (1-2): ", 1, 2, choice)) {
        return;
    }

    if (choice == 1) {
        const std::vector<SegmentEntry> segs = {
            {"Code", 1400, 1000},
            {"Heap", 6300, 400},
            {"Stack", 4300, 1100},
            {"Shared", 3200, 1100}
        };
        std::vector<std::vector<std::string>> rows;
        for (std::size_t i = 0; i < segs.size(); ++i) {
            rows.push_back({std::to_string(i), segs[i].name,
                            std::to_string(segs[i].base), std::to_string(segs[i].limit)});
        }
        ui::printTable({"Seg #", "Name", "Base", "Limit"}, rows, {true, false, true, true});

        int segNum = 0;
        int offset = 0;
        if (!input::readInt("Enter Segment # (0-3): ", 0, 3, segNum)) return;
        if (!input::readInt("Enter Offset (0-5000): ", 0, 5000, offset)) return;

        const auto tr = translateSegmentAddress(segs, segNum, offset);
        if (tr.valid) {
            ui::printSuccess(tr.message);
        } else {
            ui::printError(tr.message);
        }
    } else {
        int frames = 3;
        int delta = 5;
        const std::vector<int> refs = {1, 2, 3, 4, 1, 2, 5, 1, 2, 3, 4, 5, 6, 7, 1, 2};
        if (!input::readInt("Available physical frames for process (1-8, try 3): ", 1, 8, frames)) return;
        if (!input::readInt("Working-set window Delta (2-10, try 5): ", 2, 10, delta)) return;

        const auto ws = analyzeWorkingSetThrashing(frames, delta, refs);
        std::vector<std::vector<std::string>> rows;
        for (std::size_t i = 0; i < ws.steps.size(); ++i) {
            rows.push_back({
                std::to_string(i + 1),
                std::to_string(ws.steps[i].page),
                std::to_string(ws.steps[i].workingSetSize),
                ws.steps[i].thrashingRisk ? "THRASHING (WSS > Frames)" : "Stable"
            });
        }
        ui::printTable({"Step", "Page", "WSS(Delta)", "Status"}, rows, {true, true, true, false});
        if (ws.thrashingSteps > 0) {
            ui::printError("Demand D = max WSS (" + std::to_string(ws.maxWss) +
                           ") exceeds available frames (" + std::to_string(frames) +
                           ") -> Thrashing detected in " + std::to_string(ws.thrashingSteps) + " steps!");
        } else {
            ui::printSuccess("All working-set sizes fit within " + std::to_string(frames) + " frames (No thrashing).");
        }
    }

    ui::pauseForEnter();
}

void runMemoryTheory() {
    const std::vector<theory::TheoryTopic> topics = {
        {
            "Address Binding, Relocation, Swapping & Contiguous Allocation",
            "Theory Week 11-12 | Ch. 8",
            "Memory management binds logical addresses to physical addresses at compile, load, or execution time, "
            "using Base and Limit hardware registers to enforce relocation and protection.",
            {
                "Swapping moves processes between main memory and backing store to support higher multiprogramming.",
                "Fixed Partitions suffer from Internal Fragmentation (unused space inside an allocated partition).",
                "Variable Partitions suffer from External Fragmentation (free memory scattered in small holes; mitigated by Compaction)."
            },
            "First-Fit scans from start; Best-Fit picks smallest sufficient hole; Worst-Fit picks largest hole.",
            "  Logical Addr --> [ < Limit ? ] --yes--> [ + Base ] --> Physical Addr\n"
            "                         |--no--> TRAP: Addressing Error"
        },
        {
            "Paging, TLB, Segmentation & Paged Segmentation",
            "Theory Week 12 | Ch. 8",
            "Non-contiguous allocation eliminates external fragmentation by dividing logical memory into fixed-size "
            "Pages (mapped to physical Frames via Page Table) or logical variable-size Segments.",
            {
                "TLB (Translation Lookaside Buffer): Fast associative cache storing recent page->frame mappings.",
                "EAT = alpha * (TLB + Mem) + (1 - alpha) * (TLB + 2 * Mem).",
                "Segmentation matches programmer view (Code, Stack, Heap) using (segment#, offset) with Base & Limit.",
                "Paging with Segmentation (e.g., Multics / x86): Each segment is itself paged to eliminate external fragmentation."
            },
            "With 1024-byte pages, logical address 2050 = Page 2, Offset 2.",
            "  Logical (p, d) --> [TLB Hit?] --yes--> Frame f --> (f, d)\n"
            "                         |--no--> [Page Table Lookup] --> Frame f"
        },
        {
            "Virtual Memory, Demand Paging, Frame Allocation & Thrashing",
            "Theory Week 13, 16 | Ch. 9",
            "Virtual memory separates logical memory from physical RAM via Demand Paging: pages are loaded only when referenced.",
            {
                "Page Fault Trap: OS locates page on disk, finds/evicts a frame (FIFO, Optimal, LRU), updates page table, and restarts instruction.",
                "Belady's Anomaly: Under FIFO, more frames can unexpectedly cause more page faults (never happens in stack algorithms like Optimal/LRU).",
                "Frame Allocation: Equal, Proportional, Global vs Local replacement.",
                "Thrashing: Process spends more time paging than executing when sum(WSS) > m; detected via Working-Set Model or Page-Fault Frequency (PFF)."
            },
            "If page-fault rate climbs above upper PFF threshold and no free frames remain, the medium-term scheduler suspends a process.",
            "  CPU Util ^    /\\   <-- Thrashing begins when sum(WSS) > total frames\n"
            "           |   /  \\\n"
            "           +--+----+---------> Degree of Multiprogramming"
        }
    };
    theory::runTheoryBrowser("Module 5: Memory Management & Virtual Memory",
                             "Main Menu > Module 5 > Theory",
                             topics);
}

} // namespace

void runMenu() {
    const std::vector<ui::MenuOption> options = {
        {"Contiguous Allocation: First-Fit, Best-Fit, Worst-Fit", "SIM", runContiguousAllocatorUI},
        {"Paging & TLB Address Translation", "SIM", runPagingTranslatorUI},
        {"Page Replacement: FIFO, Optimal, LRU", "SIM", runPageReplacementUI},
        {"Segmentation & Thrashing Demo", "DEMO", runSegmentationAndThrashingDemo},
        {"Explore Theory & Diagrams (Weeks 11-13, 16)", "THEORY", runMemoryTheory}
    };
    ui::runMenuLoop("Module 5: Memory Management & Virtual Memory",
                    "Main Menu > Module 5",
                    options);
}

} // namespace osim::memory
