#include "Tests/SimulatorTests.h"

#include <cmath>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

#include "Common/ConsoleUI.h"
#include "Modules/CpuScheduling/SchedulingAlgorithms.h"
#include "Modules/Deadlocks/BankersAlgorithm.h"
#include "Modules/FileDiskManagement/FileDiskAlgorithms.h"
#include "Modules/MemoryManagement/MemoryAlgorithms.h"

namespace osim::tests {

namespace {

struct TestCounters {
    int passed = 0;
    int failed = 0;
};

void check(TestCounters& tc, bool cond, const std::string& name) {
    if (cond) {
        ++tc.passed;
        ui::printSuccess("PASS: " + name);
    } else {
        ++tc.failed;
        ui::printError("FAIL: " + name);
    }
}

bool approxEq(double a, double b, double eps = 1e-2) {
    return std::abs(a - b) <= eps;
}

void testCpuScheduling(TestCounters& tc) {
    using namespace osim::cpu;

    const std::vector<ProcessSpec> preset = {
        {"P1", 0, 8, 3},
        {"P2", 1, 4, 1},
        {"P3", 2, 9, 4},
        {"P4", 3, 5, 2}
    };

    const auto fcfs = simulateFCFS(preset);
    check(tc, approxEq(fcfs.avgWaitingTime, 8.75) && approxEq(fcfs.avgTurnaroundTime, 15.25),
          "CPU Scheduling: FCFS averages");

    const auto sjf = simulateSJF(preset, false);
    check(tc, approxEq(sjf.avgWaitingTime, 7.75) && approxEq(sjf.avgTurnaroundTime, 14.25),
          "CPU Scheduling: SJF Non-Preemptive averages");

    const auto srtf = simulateSJF(preset, true);
    check(tc, approxEq(srtf.avgWaitingTime, 6.50) && approxEq(srtf.avgTurnaroundTime, 13.00),
          "CPU Scheduling: SRTF Preemptive averages");

    const auto prioNp = simulatePriority(preset, false);
    check(tc, approxEq(prioNp.avgWaitingTime, 7.75),
          "CPU Scheduling: Priority Non-Preemptive");

    const auto prioP = simulatePriority(preset, true);
    check(tc, approxEq(prioP.avgWaitingTime, 6.50),
          "CPU Scheduling: Priority Preemptive");

    const auto rr = simulateRoundRobin(preset, 2);
    check(tc, approxEq(rr.avgWaitingTime, 12.75) && approxEq(rr.avgResponseTime, 2.00),
          "CPU Scheduling: Round Robin (Q=2)");

    // Idle CPU handling when first arrival > 0
    const auto idleCase = simulateFCFS({{"P1", 5, 3, 1}});
    check(tc, idleCase.timeline.size() == 2 && idleCase.timeline[0].pid == "IDLE" &&
                  idleCase.processes[0].completionTime == 8 &&
                  approxEq(idleCase.cpuUtilization, 37.5),
          "CPU Scheduling: Idle gap handling");

    // SJF Exponential Averaging
    const auto taus = predictNextBursts(0.5, 10.0, {6, 4, 6});
    check(tc, taus.size() == 4 && approxEq(taus[1], 8.0) && approxEq(taus[2], 6.0) &&
                  approxEq(taus[3], 6.0),
          "CPU Scheduling: SJF Next-Burst Predictor");

    // MLFQ demotion
    const auto mlfq = simulateMLFQ({{"P1", 0, 7, 1}}, 2, 4);
    check(tc, mlfq.size() == 3 && mlfq[0].queueLevel == 0 && mlfq[1].queueLevel == 1 &&
                  mlfq[2].queueLevel == 2,
          "CPU Scheduling: MLFQ queue demotion");

    // Invalid input rejection
    bool threw = false;
    try {
        simulateRoundRobin(preset, 0);
    } catch (const std::invalid_argument&) {
        threw = true;
    }
    check(tc, threw, "CPU Scheduling: Reject non-positive RR quantum");
}

void testDeadlocks(TestCounters& tc) {
    using namespace osim::deadlock;

    BankerState safe;
    safe.numProcesses = 5;
    safe.numResources = 3;
    safe.allocation = {{0, 1, 0}, {2, 0, 0}, {3, 0, 2}, {2, 1, 1}, {0, 0, 2}};
    safe.maxNeed = {{7, 5, 3}, {3, 2, 2}, {9, 0, 2}, {2, 2, 2}, {4, 3, 3}};
    safe.available = {3, 3, 2};

    const auto res = runSafetyAlgorithm(safe);
    const std::vector<int> expectedSeq = {1, 3, 4, 0, 2};
    check(tc, res.isSafe && res.safeSequence == expectedSeq,
          "Deadlocks: Banker's Safety Algorithm safe sequence");

    BankerState next;
    const auto reqOk = evaluateResourceRequest(safe, 1, {1, 0, 2}, next);
    check(tc, reqOk.validRequest && reqOk.granted && next.available == std::vector<int>({2, 3, 0}),
          "Deadlocks: Banker's Resource Request granted (P1: 1,0,2)");

    const auto reqDeny = evaluateResourceRequest(safe, 0, {3, 3, 0}, next);
    check(tc, reqDeny.validRequest && !reqDeny.granted,
          "Deadlocks: Banker's Resource Request denied when unsafe");

    const auto reqExceed = evaluateResourceRequest(safe, 1, {2, 0, 0}, next);
    check(tc, !reqExceed.validRequest && !reqExceed.granted,
          "Deadlocks: Banker's rejects request exceeding Need");

    BankerState invalid = safe;
    invalid.allocation[0][0] = 99;
    const auto badRes = runSafetyAlgorithm(invalid);
    check(tc, !badRes.isSafe, "Deadlocks: Validate Allocation <= Max");
}

void testMemoryManagement(TestCounters& tc) {
    using namespace osim::memory;

    const std::vector<int> blocks = {100, 500, 200, 300, 600};
    const std::vector<int> procs = {212, 417, 112, 426};

    const auto ff = simulateContiguousAllocation(blocks, procs, AllocationFit::FirstFit, false);
    const auto bf = simulateContiguousAllocation(blocks, procs, AllocationFit::BestFit, false);
    const auto wf = simulateContiguousAllocation(blocks, procs, AllocationFit::WorstFit, false);
    check(tc, ff.unallocatedCount == 1 && bf.unallocatedCount == 0 && wf.unallocatedCount == 1,
          "Memory: Contiguous Variable First/Best/Worst-Fit outcomes");

    const auto fixedBf = simulateContiguousAllocation(blocks, procs, AllocationFit::BestFit, true);
    check(tc, fixedBf.unallocatedCount == 0 && fixedBf.totalInternalFrag == (88 + 83 + 88 + 174),
          "Memory: Contiguous Fixed Internal Fragmentation");

    const std::vector<int> pageTable = {5, 2, -1, 7};
    const auto trValid = translateLogicalAddress(1024, pageTable, 1050);
    const auto trFault = translateLogicalAddress(1024, pageTable, 2100);
    const auto trOob = translateLogicalAddress(1024, pageTable, 5000);
    check(tc, trValid.valid && trValid.physicalAddress == 2074 &&
                  !trFault.valid && trFault.pageFault &&
                  !trOob.valid && !trOob.pageFault,
          "Memory: Paging translation, page fault & bounds check");

    check(tc, approxEq(calculateEffectiveAccessTime(0.8, 20.0, 100.0), 140.0),
          "Memory: TLB Effective Access Time (EAT)");

    const std::vector<int> refs = {7, 0, 1, 2, 0, 3, 0, 4, 2, 3, 0, 3, 2, 1, 2, 0, 1, 7, 0, 1};
    const auto fifo = simulatePageReplacement(PageReplacementAlgo::FIFO, 3, refs);
    const auto opt = simulatePageReplacement(PageReplacementAlgo::Optimal, 3, refs);
    const auto lru = simulatePageReplacement(PageReplacementAlgo::LRU, 3, refs);
    check(tc, fifo.totalFaults == 15 && opt.totalFaults == 9 && lru.totalFaults == 12,
          "Memory: Page Replacement FIFO(15), Optimal(9), LRU(12)");

    // Belady's anomaly under FIFO
    const std::vector<int> belady = {1, 2, 3, 4, 1, 2, 5, 1, 2, 3, 4, 5};
    const auto f3 = simulatePageReplacement(PageReplacementAlgo::FIFO, 3, belady);
    const auto f4 = simulatePageReplacement(PageReplacementAlgo::FIFO, 4, belady);
    check(tc, f3.totalFaults == 9 && f4.totalFaults == 10,
          "Memory: FIFO Belady's anomaly check (9 faults @3 -> 10 faults @4)");

    // Segmentation & Working-Set thrashing
    const std::vector<SegmentEntry> segs = {{"Code", 1400, 1000}, {"Heap", 6300, 400}};
    check(tc, translateSegmentAddress(segs, 0, 200).physicalAddress == 1600 &&
                  !translateSegmentAddress(segs, 1, 500).valid,
          "Memory: Segmentation base+limit translation & trap");

    const auto ws = analyzeWorkingSetThrashing(3, 5, {1, 2, 3, 4, 1, 2, 5});
    check(tc, ws.maxWss == 5 && ws.thrashingSteps == 4,
          "Memory: Working-set thrashing detection");
}

void testFileAndDisk(TestCounters& tc) {
    using namespace osim::filedisk;

    const std::vector<FileRequest> files = {{"F1", 3}, {"F2", 4}, {"F3", 5}};
    const std::vector<int> used = {0, 1, 5, 10, 15, 20};
    const auto contig = simulateFileAllocation(FileAllocMethod::Contiguous, 24, used, files);
    const auto linked = simulateFileAllocation(FileAllocMethod::Linked, 24, used, files);
    const auto indexed = simulateFileAllocation(FileAllocMethod::Indexed, 24, used, files);
    check(tc, contig.entries[0].allocated && !contig.entries[2].allocated &&
                  linked.entries[2].allocated && indexed.entries[2].allocated &&
                  indexed.entries[2].indexBlock >= 0,
          "FileSys: Contiguous vs Linked vs Indexed allocation");

    const auto freeRep = analyzeFreeSpace(8, {0, 1, 5}, 3);
    check(tc, freeRep.bitVector == "00111011" && freeRep.countingRuns.size() == 2 &&
                  freeRep.countingRuns[0].first == 2 && freeRep.countingRuns[0].second == 3,
          "FileSys: Bit Vector & Counting free-space runs");

    const std::vector<int> diskReqs = {98, 183, 37, 122, 14, 124, 65, 67};
    const auto dFcfs = simulateDiskScheduling(DiskSchedAlgo::FCFS, 53, 199, true, diskReqs);
    const auto dSstf = simulateDiskScheduling(DiskSchedAlgo::SSTF, 53, 199, true, diskReqs);
    const auto dScanUp = simulateDiskScheduling(DiskSchedAlgo::SCAN, 53, 199, true, diskReqs);
    const auto dScanDn = simulateDiskScheduling(DiskSchedAlgo::SCAN, 53, 199, false, diskReqs);
    const auto dCscan = simulateDiskScheduling(DiskSchedAlgo::CSCAN, 53, 199, true, diskReqs);
    check(tc, dFcfs.totalHeadMovement == 640 &&
                  dSstf.totalHeadMovement == 236 &&
                  dScanUp.totalHeadMovement == 331 &&
                  dScanDn.totalHeadMovement == 236 &&
                  dCscan.totalHeadMovement == 382,
          "Disk I/O: FCFS(640), SSTF(236), SCAN Up(331)/Down(236), C-SCAN(382)");
}

} // namespace

bool runAllTests() {
    ui::printSectionHeader("Automated Simulator Regression Tests", "Self-Test Suite");
    TestCounters tc;

    testCpuScheduling(tc);
    testDeadlocks(tc);
    testMemoryManagement(tc);
    testFileAndDisk(tc);

    ui::printDivider('-', 76);
    std::cout << "  Passed: " << tc.passed << "  |  Failed: " << tc.failed
              << "  |  Total: " << (tc.passed + tc.failed) << "\n";
    if (tc.failed == 0) {
        ui::printSuccess("All automated tests PASSED.");
        return true;
    }
    ui::printError("Some automated tests FAILED.");
    return false;
}

} // namespace osim::tests
