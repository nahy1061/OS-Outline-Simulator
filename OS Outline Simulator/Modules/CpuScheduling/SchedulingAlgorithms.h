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

} // namespace osim::cpu
