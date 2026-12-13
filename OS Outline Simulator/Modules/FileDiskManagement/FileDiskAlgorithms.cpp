#include "Modules/FileDiskManagement/FileDiskAlgorithms.h"

#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace osim::filedisk {

FileAllocationResult simulateFileAllocation(FileAllocMethod method,
                                            int totalBlocks,
                                            const std::vector<int>& preUsedBlocks,
                                            const std::vector<FileRequest>& files) {
    if (totalBlocks <= 0) {
        throw std::invalid_argument("Total disk blocks must be > 0.");
    }

    FileAllocationResult res;
    switch (method) {
        case FileAllocMethod::Contiguous: res.methodName = "Contiguous Allocation"; break;
        case FileAllocMethod::Linked:     res.methodName = "Linked Allocation"; break;
        case FileAllocMethod::Indexed:    res.methodName = "Indexed Allocation"; break;
    }
    res.totalBlocks = totalBlocks;
    res.diskMap.assign(static_cast<std::size_t>(totalBlocks), "");

    for (int b : preUsedBlocks) {
        if (b >= 0 && b < totalBlocks) {
            res.diskMap[static_cast<std::size_t>(b)] = "SYS";
        }
    }

    for (const auto& f : files) {
        if (f.blocksNeeded <= 0) {
            continue;
        }
        FileAllocEntry entry;
        entry.name = f.name;
        entry.blocksNeeded = f.blocksNeeded;

        if (method == FileAllocMethod::Contiguous) {
            int runStart = -1;
            int runLen = 0;
            for (int b = 0; b < totalBlocks; ++b) {
                if (res.diskMap[static_cast<std::size_t>(b)].empty()) {
                    if (runStart == -1) {
                        runStart = b;
                    }
                    ++runLen;
                    if (runLen == f.blocksNeeded) {
                        break;
                    }
                } else {
                    runStart = -1;
                    runLen = 0;
                }
            }

            if (runLen == f.blocksNeeded && runStart != -1) {
                entry.allocated = true;
                for (int k = 0; k < f.blocksNeeded; ++k) {
                    const int blk = runStart + k;
                    res.diskMap[static_cast<std::size_t>(blk)] = f.name;
                    entry.dataBlocks.push_back(blk);
                }
                entry.note = "Start=" + std::to_string(runStart) + ", Len=" + std::to_string(f.blocksNeeded);
            } else {
                entry.allocated = false;
                entry.note = "Failed (no contiguous run of " + std::to_string(f.blocksNeeded) + " blocks)";
            }
        } else {
            std::vector<int> freeList;
            for (int b = 0; b < totalBlocks; ++b) {
                if (res.diskMap[static_cast<std::size_t>(b)].empty()) {
                    freeList.push_back(b);
                }
            }

            const std::size_t neededTotal = static_cast<std::size_t>(f.blocksNeeded) +
                                            (method == FileAllocMethod::Indexed ? 1U : 0U);
            if (freeList.size() < neededTotal) {
                entry.allocated = false;
                entry.note = "Failed (insufficient free blocks; needed " + std::to_string(neededTotal) + ")";
            } else {
                entry.allocated = true;
                std::size_t cursor = 0;
                if (method == FileAllocMethod::Indexed) {
                    entry.indexBlock = freeList[cursor++];
                    res.diskMap[static_cast<std::size_t>(entry.indexBlock)] = f.name + "*";
                }
                for (int k = 0; k < f.blocksNeeded; ++k) {
                    const int blk = freeList[cursor++];
                    res.diskMap[static_cast<std::size_t>(blk)] = f.name;
                    entry.dataBlocks.push_back(blk);
                }
                if (method == FileAllocMethod::Linked) {
                    entry.note = "Start=" + std::to_string(entry.dataBlocks.front()) +
                                 ", End=" + std::to_string(entry.dataBlocks.back());
                } else {
                    entry.note = "Index Block=" + std::to_string(entry.indexBlock);
                }
            }
        }
        res.entries.push_back(std::move(entry));
    }

    for (const auto& slot : res.diskMap) {
        if (slot.empty()) {
            ++res.freeBlocksRemaining;
        }
    }
    return res;
}

FreeSpaceReport analyzeFreeSpace(int totalBlocks,
                                 const std::vector<int>& usedBlocks,
                                 int groupSize) {
    if (totalBlocks <= 0 || groupSize < 2) {
        throw std::invalid_argument("Invalid totalBlocks or groupSize.");
    }
    std::vector<bool> used(static_cast<std::size_t>(totalBlocks), false);
    for (int b : usedBlocks) {
        if (b >= 0 && b < totalBlocks) {
            used[static_cast<std::size_t>(b)] = true;
        }
    }

    FreeSpaceReport rep;
    rep.totalBlocks = totalBlocks;
    rep.bitVector.reserve(static_cast<std::size_t>(totalBlocks));
    for (int b = 0; b < totalBlocks; ++b) {
        const bool isFree = !used[static_cast<std::size_t>(b)];
        rep.bitVector.push_back(isFree ? '1' : '0');
        if (isFree) {
            rep.freeBlocks.push_back(b);
        }
    }

    // Grouping: each index block stores up to groupSize free block addresses
    for (std::size_t i = 0; i < rep.freeBlocks.size();) {
        const int holder = rep.freeBlocks[i++];
        std::vector<int> entries;
        for (int k = 0; k < groupSize && i < rep.freeBlocks.size(); ++k) {
            entries.push_back(rep.freeBlocks[i++]);
        }
        rep.groups.push_back({holder, std::move(entries)});
    }

    // Counting: (startFreeBlock, contiguousCount)
    for (std::size_t i = 0; i < rep.freeBlocks.size();) {
        const int start = rep.freeBlocks[i];
        int count = 1;
        while (i + static_cast<std::size_t>(count) < rep.freeBlocks.size() &&
               rep.freeBlocks[i + static_cast<std::size_t>(count)] == start + count) {
            ++count;
        }
        rep.countingRuns.push_back({start, count});
        i += static_cast<std::size_t>(count);
    }

    return rep;
}

DiskSchedulingResult simulateDiskScheduling(DiskSchedAlgo algo,
                                            int initialHead,
                                            int diskMaxCylinder,
                                            bool moveUp,
                                            const std::vector<int>& requests) {
    if (diskMaxCylinder <= 0 || initialHead < 0 || initialHead > diskMaxCylinder || requests.empty()) {
        throw std::invalid_argument("Invalid disk scheduling parameters.");
    }
    for (int r : requests) {
        if (r < 0 || r > diskMaxCylinder) {
            throw std::invalid_argument("Disk request cylinder out of range.");
        }
    }

    DiskSchedulingResult res;
    res.initialHead = initialHead;
    res.diskMaxCylinder = diskMaxCylinder;
    res.visitSequence.push_back(initialHead);

    if (algo == DiskSchedAlgo::FCFS) {
        res.algorithmName = "FCFS";
        for (int r : requests) {
            res.visitSequence.push_back(r);
        }
    } else if (algo == DiskSchedAlgo::SSTF) {
        res.algorithmName = "SSTF";
        std::vector<int> pending = requests;
        int cur = initialHead;
        while (!pending.empty()) {
            auto bestIt = pending.begin();
            int bestDist = std::abs(*bestIt - cur);
            for (auto it = pending.begin(); it != pending.end(); ++it) {
                const int d = std::abs(*it - cur);
                if (d < bestDist) {
                    bestDist = d;
                    bestIt = it;
                }
            }
            cur = *bestIt;
            res.visitSequence.push_back(cur);
            pending.erase(bestIt);
        }
    } else {
        std::vector<int> left;
        std::vector<int> right;
        for (int r : requests) {
            if (r < initialHead) {
                left.push_back(r);
            } else {
                right.push_back(r);
            }
        }
        std::sort(left.begin(), left.end());
        std::sort(right.begin(), right.end());

        if (algo == DiskSchedAlgo::SCAN) {
            res.algorithmName = std::string("SCAN (") + (moveUp ? "Up" : "Down") + ")";
            if (moveUp) {
                for (int r : right) res.visitSequence.push_back(r);
                if (!left.empty()) {
                    if (res.visitSequence.back() != diskMaxCylinder) {
                        res.visitSequence.push_back(diskMaxCylinder);
                    }
                    for (auto it = left.rbegin(); it != left.rend(); ++it) {
                        res.visitSequence.push_back(*it);
                    }
                }
            } else {
                for (auto it = left.rbegin(); it != left.rend(); ++it) {
                    res.visitSequence.push_back(*it);
                }
                if (!right.empty()) {
                    if (res.visitSequence.back() != 0) {
                        res.visitSequence.push_back(0);
                    }
                    for (int r : right) res.visitSequence.push_back(r);
                }
            }
        } else {
            res.algorithmName = std::string("C-SCAN (") + (moveUp ? "Up" : "Down") + ")";
            if (moveUp) {
                for (int r : right) res.visitSequence.push_back(r);
                if (!left.empty()) {
                    if (res.visitSequence.back() != diskMaxCylinder) {
                        res.visitSequence.push_back(diskMaxCylinder);
                    }
                    res.visitSequence.push_back(0);
                    for (int r : left) res.visitSequence.push_back(r);
                }
            } else {
                for (auto it = left.rbegin(); it != left.rend(); ++it) {
                    res.visitSequence.push_back(*it);
                }
                if (!right.empty()) {
                    if (res.visitSequence.back() != 0) {
                        res.visitSequence.push_back(0);
                    }
                    res.visitSequence.push_back(diskMaxCylinder);
                    for (auto it = right.rbegin(); it != right.rend(); ++it) {
                        res.visitSequence.push_back(*it);
                    }
                }
            }
        }
    }

    for (std::size_t i = 1; i < res.visitSequence.size(); ++i) {
        res.totalHeadMovement += std::abs(res.visitSequence[i] - res.visitSequence[i - 1]);
    }
    res.avgSeekLength = static_cast<double>(res.totalHeadMovement) /
                        static_cast<double>(requests.size());
    return res;
}

} // namespace osim::filedisk
