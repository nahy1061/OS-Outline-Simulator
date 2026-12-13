#pragma once

#include <string>
#include <utility>
#include <vector>

namespace osim::filedisk {

enum class FileAllocMethod {
    Contiguous,
    Linked,
    Indexed
};

struct FileRequest {
    std::string name;
    int blocksNeeded = 1;
};

struct FileAllocEntry {
    std::string name;
    int blocksNeeded = 0;
    bool allocated = false;
    int indexBlock = -1;            // Indexed only
    std::vector<int> dataBlocks;    // Ordered list of allocated block IDs
    std::string note;
};

struct FileAllocationResult {
    std::string methodName;
    int totalBlocks = 0;
    std::vector<std::string> diskMap; // "" if free, else file label or "RES"
    std::vector<FileAllocEntry> entries;
    int freeBlocksRemaining = 0;
};

FileAllocationResult simulateFileAllocation(FileAllocMethod method,
                                            int totalBlocks,
                                            const std::vector<int>& preUsedBlocks,
                                            const std::vector<FileRequest>& files);

struct FreeSpaceReport {
    int totalBlocks = 0;
    std::vector<int> freeBlocks;
    std::string bitVector; // '1' = Free, '0' = Used
    std::vector<std::pair<int, std::vector<int>>> groups; // Grouping (block holding addresses)
    std::vector<std::pair<int, int>> countingRuns;        // (startBlock, runLength)
};

FreeSpaceReport analyzeFreeSpace(int totalBlocks,
                                 const std::vector<int>& usedBlocks,
                                 int groupSize = 3);

enum class DiskSchedAlgo {
    FCFS,
    SSTF,
    SCAN,
    CSCAN
};

struct DiskSchedulingResult {
    std::string algorithmName;
    int initialHead = 0;
    int diskMaxCylinder = 199;
    std::vector<int> visitSequence; // Starts with initialHead
    int totalHeadMovement = 0;
    double avgSeekLength = 0.0;
};

DiskSchedulingResult simulateDiskScheduling(DiskSchedAlgo algo,
                                            int initialHead,
                                            int diskMaxCylinder,
                                            bool moveUp,
                                            const std::vector<int>& requests);

} // namespace osim::filedisk
