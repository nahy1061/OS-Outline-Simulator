#include "Modules/MemoryManagement/MemoryAlgorithms.h"

#include <algorithm>
#include <limits>
#include <stdexcept>

namespace osim::memory {

namespace {

std::string fitName(AllocationFit fit, bool fixed) {
    std::string base;
    switch (fit) {
        case AllocationFit::FirstFit: base = "First-Fit"; break;
        case AllocationFit::BestFit:  base = "Best-Fit";  break;
        case AllocationFit::WorstFit: base = "Worst-Fit"; break;
    }
    return base + (fixed ? " (Fixed Partitions)" : " (Variable Partitions)");
}

struct BlockSlot {
    int originalId = 0;
    int size = 0;
    bool free = true;
    std::string owner;
};

int chooseSlot(const std::vector<BlockSlot>& slots, int needed, AllocationFit fit) {
    int chosen = -1;
    for (std::size_t i = 0; i < slots.size(); ++i) {
        if (!slots[i].free || slots[i].size < needed) {
            continue;
        }
        if (fit == AllocationFit::FirstFit) {
            return static_cast<int>(i);
        }
        if (chosen == -1) {
            chosen = static_cast<int>(i);
            continue;
        }
        if (fit == AllocationFit::BestFit && slots[i].size < slots[static_cast<std::size_t>(chosen)].size) {
            chosen = static_cast<int>(i);
        } else if (fit == AllocationFit::WorstFit && slots[i].size > slots[static_cast<std::size_t>(chosen)].size) {
            chosen = static_cast<int>(i);
        }
    }
    return chosen;
}

} // namespace

ContiguousAllocationResult simulateContiguousAllocation(
    const std::vector<int>& blockSizes,
    const std::vector<int>& processSizes,
    AllocationFit fit,
    bool fixedPartitions) {
    if (blockSizes.empty() || processSizes.empty()) {
        throw std::invalid_argument("Block sizes and process sizes cannot be empty.");
    }

    std::vector<BlockSlot> slots;
    slots.reserve(blockSizes.size());
    int totalMem = 0;
    for (std::size_t i = 0; i < blockSizes.size(); ++i) {
        if (blockSizes[i] <= 0) {
            throw std::invalid_argument("All block sizes must be positive.");
        }
        slots.push_back({static_cast<int>(i + 1), blockSizes[i], true, ""});
        totalMem += blockSizes[i];
    }

    ContiguousAllocationResult res;
    res.strategyName = fitName(fit, fixedPartitions);
    res.fixedPartitions = fixedPartitions;
    res.totalMemory = totalMem;

    for (std::size_t p = 0; p < processSizes.size(); ++p) {
        const int req = processSizes[p];
        if (req <= 0) {
            throw std::invalid_argument("All process sizes must be positive.");
        }

        ProcessAllocOutcome outcome;
        outcome.processIndex = static_cast<int>(p + 1);
        outcome.processSize = req;

        const int idx = chooseSlot(slots, req, fit);
        if (idx == -1) {
            outcome.allocated = false;
            ++res.unallocatedCount;
            res.outcomes.push_back(outcome);
            continue;
        }

        const auto sIdx = static_cast<std::size_t>(idx);
        const int origId = slots[sIdx].originalId;
        const int slotSize = slots[sIdx].size;

        outcome.allocated = true;
        outcome.partitionId = origId;
        outcome.originalBlockSize = slotSize;
        res.totalAllocated += req;

        if (fixedPartitions) {
            const int frag = slotSize - req;
            outcome.internalFragmentation = frag;
            res.totalInternalFrag += frag;
            slots[sIdx].free = false;
            slots[sIdx].owner = "P" + std::to_string(p + 1) + " (" + std::to_string(req) +
                                "/" + std::to_string(slotSize) + ")";
        } else {
            const int remainder = slotSize - req;
            slots[sIdx].free = false;
            slots[sIdx].size = req;
            slots[sIdx].owner = "P" + std::to_string(p + 1) + " (" + std::to_string(req) + ")";
            if (remainder > 0) {
                slots.insert(slots.begin() + static_cast<std::ptrdiff_t>(idx + 1),
                             BlockSlot{origId, remainder, true, ""});
            }
        }

        res.outcomes.push_back(outcome);
    }

    for (const auto& slot : slots) {
        if (slot.free) {
            res.totalFree += slot.size;
            res.memoryMap.push_back({"Free [B" + std::to_string(slot.originalId) + ": " +
                                     std::to_string(slot.size) + "]",
                                     slot.size, true});
        } else {
            res.memoryMap.push_back({slot.owner, slot.size, false});
        }
    }

    return res;
}

PagingTranslationResult translateLogicalAddress(int pageSize,
                                                const std::vector<int>& pageTable,
                                                int logicalAddress) {
    PagingTranslationResult res;
    res.logicalAddress = logicalAddress;

    if (pageSize <= 0 || pageTable.empty()) {
        res.message = "Invalid paging configuration.";
        return res;
    }
    if (logicalAddress < 0) {
        res.message = "Logical address cannot be negative.";
        return res;
    }

    res.pageNumber = logicalAddress / pageSize;
    res.offset = logicalAddress % pageSize;

    if (res.pageNumber >= static_cast<int>(pageTable.size())) {
        res.message = "Addressing error: Page #" + std::to_string(res.pageNumber) +
                      " exceeds process page table limit (" +
                      std::to_string(pageTable.size()) + " pages).";
        return res;
    }

    const int frame = pageTable[static_cast<std::size_t>(res.pageNumber)];
    if (frame < 0) {
        res.pageFault = true;
        res.message = "PAGE FAULT: Page #" + std::to_string(res.pageNumber) +
                      " is not currently mapped to a physical frame.";
        return res;
    }

    res.valid = true;
    res.frameNumber = frame;
    res.physicalAddress = frame * pageSize + res.offset;
    res.message = "Translated successfully.";
    return res;
}

double calculateEffectiveAccessTime(double tlbHitRatio, double tlbLookupNs, double memAccessNs) {
    return tlbHitRatio * (tlbLookupNs + memAccessNs) +
           (1.0 - tlbHitRatio) * (tlbLookupNs + 2.0 * memAccessNs);
}

PageReplacementResult simulatePageReplacement(PageReplacementAlgo algo,
                                              int frameCount,
                                              const std::vector<int>& referenceString) {
    if (frameCount <= 0 || referenceString.empty()) {
        throw std::invalid_argument("Frame count must be > 0 and reference string cannot be empty.");
    }

    PageReplacementResult res;
    switch (algo) {
        case PageReplacementAlgo::FIFO:    res.algorithmName = "FIFO (First-In, First-Out)"; break;
        case PageReplacementAlgo::Optimal: res.algorithmName = "Optimal (OPT)"; break;
        case PageReplacementAlgo::LRU:     res.algorithmName = "LRU (Least Recently Used)"; break;
    }
    res.frameCount = frameCount;
    res.referenceString = referenceString;

    std::vector<int> frames(static_cast<std::size_t>(frameCount), -1);
    std::vector<int> loadedAt(static_cast<std::size_t>(frameCount), -1);
    std::vector<int> lastUsedAt(static_cast<std::size_t>(frameCount), -1);

    for (std::size_t t = 0; t < referenceString.size(); ++t) {
        const int page = referenceString[t];
        PageStep step;
        step.page = page;

        auto it = std::find(frames.begin(), frames.end(), page);
        if (it != frames.end()) {
            const auto slot = static_cast<std::size_t>(std::distance(frames.begin(), it));
            lastUsedAt[slot] = static_cast<int>(t);
            step.isFault = false;
            ++res.totalHits;
        } else {
            step.isFault = true;
            ++res.totalFaults;

            auto emptyIt = std::find(frames.begin(), frames.end(), -1);
            if (emptyIt != frames.end()) {
                const auto slot = static_cast<std::size_t>(std::distance(frames.begin(), emptyIt));
                frames[slot] = page;
                loadedAt[slot] = static_cast<int>(t);
                lastUsedAt[slot] = static_cast<int>(t);
            } else {
                std::size_t victim = 0;
                if (algo == PageReplacementAlgo::FIFO) {
                    for (std::size_t f = 1; f < frames.size(); ++f) {
                        if (loadedAt[f] < loadedAt[victim]) {
                            victim = f;
                        }
                    }
                } else if (algo == PageReplacementAlgo::LRU) {
                    for (std::size_t f = 1; f < frames.size(); ++f) {
                        if (lastUsedAt[f] < lastUsedAt[victim]) {
                            victim = f;
                        }
                    }
                } else {
                    int farthestUse = -1;
                    for (std::size_t f = 0; f < frames.size(); ++f) {
                        int nextUse = std::numeric_limits<int>::max();
                        for (std::size_t k = t + 1; k < referenceString.size(); ++k) {
                            if (referenceString[k] == frames[f]) {
                                nextUse = static_cast<int>(k);
                                break;
                            }
                        }
                        if (nextUse > farthestUse) {
                            farthestUse = nextUse;
                            victim = f;
                        }
                    }
                }

                step.replacedPage = frames[victim];
                frames[victim] = page;
                loadedAt[victim] = static_cast<int>(t);
                lastUsedAt[victim] = static_cast<int>(t);
            }
        }

        step.frames = frames;
        res.steps.push_back(std::move(step));
    }

    const double total = static_cast<double>(referenceString.size());
    res.faultRate = 100.0 * res.totalFaults / total;
    res.hitRate = 100.0 * res.totalHits / total;
    return res;
}

SegmentTranslationResult translateSegmentAddress(const std::vector<SegmentEntry>& table,
                                                 int segmentNumber,
                                                 int offset) {
    SegmentTranslationResult res;
    res.segmentNumber = segmentNumber;
    res.offset = offset;

    if (segmentNumber < 0 || segmentNumber >= static_cast<int>(table.size())) {
        res.message = "TRAP: Invalid segment number " + std::to_string(segmentNumber) + ".";
        return res;
    }
    const auto& seg = table[static_cast<std::size_t>(segmentNumber)];
    if (offset < 0 || offset >= seg.limit) {
        res.message = "TRAP (Segmentation Fault): Offset " + std::to_string(offset) +
                      " >= Limit " + std::to_string(seg.limit) + " in segment '" + seg.name + "'.";
        return res;
    }

    res.valid = true;
    res.physicalAddress = seg.base + offset;
    res.message = "Physical Address = " + std::to_string(seg.base) + " + " +
                  std::to_string(offset) + " = " + std::to_string(res.physicalAddress);
    return res;
}

WorkingSetResult analyzeWorkingSetThrashing(int totalFrames,
                                            int windowDelta,
                                            const std::vector<int>& refs) {
    if (totalFrames <= 0 || windowDelta <= 0 || refs.empty()) {
        throw std::invalid_argument("Invalid parameters for working-set analysis.");
    }
    WorkingSetResult res;
    res.totalFrames = totalFrames;
    res.windowDelta = windowDelta;

    for (std::size_t i = 0; i < refs.size(); ++i) {
        const std::size_t start = (i + 1 > static_cast<std::size_t>(windowDelta))
                                      ? (i + 1 - static_cast<std::size_t>(windowDelta))
                                      : 0;
        std::vector<int> uniquePages;
        for (std::size_t k = start; k <= i; ++k) {
            if (std::find(uniquePages.begin(), uniquePages.end(), refs[k]) == uniquePages.end()) {
                uniquePages.push_back(refs[k]);
            }
        }
        const int wss = static_cast<int>(uniquePages.size());
        const bool risk = (wss > totalFrames);
        res.maxWss = std::max(res.maxWss, wss);
        if (risk) {
            ++res.thrashingSteps;
        }
        res.steps.push_back({refs[i], wss, risk});
    }
    return res;
}

} // namespace osim::memory
