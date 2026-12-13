#pragma once

#include <string>
#include <vector>

namespace osim::memory {

enum class AllocationFit {
    FirstFit,
    BestFit,
    WorstFit
};

struct MemorySegment {
    std::string label; // e.g., "P1", "Free", "Free (IntFrag)"
    int size = 0;
    bool isFree = true;
};

struct ProcessAllocOutcome {
    int processIndex = 0;
    int processSize = 0;
    bool allocated = false;
    int partitionId = -1; // 1-based original block ID when allocated
    int originalBlockSize = 0;
    int internalFragmentation = 0;
};

struct ContiguousAllocationResult {
    std::string strategyName;
    bool fixedPartitions = false;
    std::vector<ProcessAllocOutcome> outcomes;
    std::vector<MemorySegment> memoryMap;
    int totalMemory = 0;
    int totalAllocated = 0;
    int totalFree = 0;
    int totalInternalFrag = 0;
    int unallocatedCount = 0;
};

ContiguousAllocationResult simulateContiguousAllocation(
    const std::vector<int>& blockSizes,
    const std::vector<int>& processSizes,
    AllocationFit fit,
    bool fixedPartitions);

struct PagingTranslationResult {
    bool valid = false;
    bool pageFault = false;
    int logicalAddress = 0;
    int pageNumber = 0;
    int offset = 0;
    int frameNumber = -1;
    int physicalAddress = -1;
    std::string message;
};

PagingTranslationResult translateLogicalAddress(int pageSize,
                                                const std::vector<int>& pageTable,
                                                int logicalAddress);

double calculateEffectiveAccessTime(double tlbHitRatio, double tlbLookupNs, double memAccessNs);

enum class PageReplacementAlgo {
    FIFO,
    Optimal,
    LRU
};

struct PageStep {
    int page = 0;
    std::vector<int> frames; // -1 denotes empty slot
    bool isFault = false;
    int replacedPage = -1;   // -1 if hit or empty slot filled
};

struct PageReplacementResult {
    std::string algorithmName;
    int frameCount = 0;
    std::vector<int> referenceString;
    std::vector<PageStep> steps;
    int totalFaults = 0;
    int totalHits = 0;
    double faultRate = 0.0; // percentage [0, 100]
    double hitRate = 0.0;   // percentage [0, 100]
};

PageReplacementResult simulatePageReplacement(PageReplacementAlgo algo,
                                              int frameCount,
                                              const std::vector<int>& referenceString);

struct SegmentEntry {
    std::string name;
    int base = 0;
    int limit = 0;
};

struct SegmentTranslationResult {
    bool valid = false;
    int segmentNumber = 0;
    int offset = 0;
    int physicalAddress = -1;
    std::string message;
};

SegmentTranslationResult translateSegmentAddress(const std::vector<SegmentEntry>& table,
                                                 int segmentNumber,
                                                 int offset);

struct WorkingSetStep {
    int page = 0;
    int workingSetSize = 0;
    bool thrashingRisk = false;
};

struct WorkingSetResult {
    int totalFrames = 0;
    int windowDelta = 0;
    int maxWss = 0;
    int thrashingSteps = 0;
    std::vector<WorkingSetStep> steps;
};

WorkingSetResult analyzeWorkingSetThrashing(int totalFrames,
                                            int windowDelta,
                                            const std::vector<int>& refs);

} // namespace osim::memory
