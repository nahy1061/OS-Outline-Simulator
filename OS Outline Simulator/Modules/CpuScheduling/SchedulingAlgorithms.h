#pragma once

#include <string>
#include <vector>

namespace osim::cpu {

struct ProcessSpec {
    std::string pid;
    int arrivalTime = 0;
    int burstTime = 1;
    int priority = 1; // Lower value = higher priority
};

struct GanttSegment {
    std::string pid; // "IDLE" when CPU is idle
    int startTime = 0;
    int endTime = 0;
};

struct ScheduledProcessResult {
    std::string pid;
    int arrivalTime = 0;
    int burstTime = 0;
    int priority = 0;
    int completionTime = 0;
    int turnaroundTime = 0;
    int waitingTime = 0;
    int responseTime = 0;
};

struct SchedulingResult {
    std::string algorithmName;
    std::vector<GanttSegment> timeline;
    std::vector<ScheduledProcessResult> processes;
    double avgTurnaroundTime = 0.0;
    double avgWaitingTime = 0.0;
    double avgResponseTime = 0.0;
    double cpuUtilization = 0.0; // percentage [0, 100]
    double throughput = 0.0;     // processes per unit time
    int totalTime = 0;
};

SchedulingResult simulateFCFS(const std::vector<ProcessSpec>& processes);
SchedulingResult simulateSJF(const std::vector<ProcessSpec>& processes, bool preemptive);
SchedulingResult simulatePriority(const std::vector<ProcessSpec>& processes, bool preemptive);
SchedulingResult simulateRoundRobin(const std::vector<ProcessSpec>& processes, int quantum);

/// Exponential averaging for SJF burst prediction: tau_{n+1} = alpha * t_n + (1 - alpha) * tau_n.
std::vector<double> predictNextBursts(double alpha,
                                      double initialTau,
                                      const std::vector<int>& actualBursts);

struct MlfqSlice {
    std::string pid;
    int queueLevel = 0; // 0 (highest), 1, 2 (lowest)
    int startTime = 0;
    int endTime = 0;
    bool demoted = false;
};

/// 3-level MLFQ simulation (Q0: RR q0, Q1: RR q1, Q2: FCFS).
std::vector<MlfqSlice> simulateMLFQ(const std::vector<ProcessSpec>& processes,
                                    int q0Quantum = 2,
                                    int q1Quantum = 4);

} // namespace osim::cpu
