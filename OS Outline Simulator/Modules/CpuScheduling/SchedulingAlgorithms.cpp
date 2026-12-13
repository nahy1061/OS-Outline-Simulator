#include "Modules/CpuScheduling/SchedulingAlgorithms.h"

#include <algorithm>
#include <numeric>
#include <queue>
#include <stdexcept>

namespace osim::cpu {

namespace {

struct ProcessRuntime {
    ProcessSpec spec;
    std::size_t inputIndex = 0;
    int remaining = 0;
    int firstStart = -1;
    int completion = 0;
    bool done = false;
};

std::vector<ProcessRuntime> initRuntime(const std::vector<ProcessSpec>& processes) {
    if (processes.empty()) {
        throw std::invalid_argument("Process list cannot be empty.");
    }
    std::vector<ProcessRuntime> rt;
    rt.reserve(processes.size());
    for (std::size_t i = 0; i < processes.size(); ++i) {
        if (processes[i].arrivalTime < 0 || processes[i].burstTime <= 0) {
            throw std::invalid_argument("Arrival time must be >= 0 and burst time must be > 0.");
        }
        rt.push_back({processes[i], i, processes[i].burstTime, -1, 0, false});
    }
    std::sort(rt.begin(), rt.end(), [](const ProcessRuntime& a, const ProcessRuntime& b) {
        if (a.spec.arrivalTime != b.spec.arrivalTime) {
            return a.spec.arrivalTime < b.spec.arrivalTime;
        }
        return a.inputIndex < b.inputIndex;
    });
    return rt;
}

void appendGantt(std::vector<GanttSegment>& timeline, const std::string& pid, int start, int end) {
    if (end <= start) {
        return;
    }
    if (!timeline.empty() && timeline.back().pid == pid && timeline.back().endTime == start) {
        timeline.back().endTime = end;
    } else {
        timeline.push_back({pid, start, end});
    }
}

SchedulingResult finalizeResult(const std::string& name,
                                std::vector<ProcessRuntime>& rt,
                                std::vector<GanttSegment> timeline,
                                int totalTime,
                                int busyTime) {
    // Restore original input order for clean tabular reporting
    std::sort(rt.begin(), rt.end(), [](const ProcessRuntime& a, const ProcessRuntime& b) {
        return a.inputIndex < b.inputIndex;
    });

    SchedulingResult res;
    res.algorithmName = name;
    res.timeline = std::move(timeline);
    res.totalTime = totalTime;

    double sumTat = 0.0;
    double sumWt = 0.0;
    double sumRt = 0.0;

    for (const auto& p : rt) {
        const int tat = p.completion - p.spec.arrivalTime;
        const int wt = tat - p.spec.burstTime;
        const int resp = p.firstStart - p.spec.arrivalTime;

        res.processes.push_back({
            p.spec.pid,
            p.spec.arrivalTime,
            p.spec.burstTime,
            p.spec.priority,
            p.completion,
            tat,
            wt,
            resp
        });

        sumTat += tat;
        sumWt += wt;
        sumRt += resp;
    }

    const double n = static_cast<double>(rt.size());
    res.avgTurnaroundTime = sumTat / n;
    res.avgWaitingTime = sumWt / n;
    res.avgResponseTime = sumRt / n;
    res.cpuUtilization = (totalTime > 0) ? (100.0 * busyTime / totalTime) : 0.0;
    res.throughput = (totalTime > 0) ? (n / totalTime) : 0.0;
    return res;
}

template <typename BetterFn>
SchedulingResult runNonPreemptive(const std::string& name,
                                  const std::vector<ProcessSpec>& processes,
                                  BetterFn isBetter) {
    auto rt = initRuntime(processes);
    std::vector<GanttSegment> timeline;
    std::size_t completed = 0;
    int currentTime = 0;
    int busyTime = 0;

    while (completed < rt.size()) {
        int bestIdx = -1;
        for (std::size_t i = 0; i < rt.size(); ++i) {
            if (!rt[i].done && rt[i].spec.arrivalTime <= currentTime) {
                if (bestIdx == -1 || isBetter(rt[i], rt[static_cast<std::size_t>(bestIdx)])) {
                    bestIdx = static_cast<int>(i);
                }
            }
        }

        if (bestIdx == -1) {
            int nextArrival = -1;
            for (const auto& p : rt) {
                if (!p.done && (nextArrival == -1 || p.spec.arrivalTime < nextArrival)) {
                    nextArrival = p.spec.arrivalTime;
                }
            }
            appendGantt(timeline, "IDLE", currentTime, nextArrival);
            currentTime = nextArrival;
            continue;
        }

        auto& chosen = rt[static_cast<std::size_t>(bestIdx)];
        chosen.firstStart = currentTime;
        const int end = currentTime + chosen.spec.burstTime;
        appendGantt(timeline, chosen.spec.pid, currentTime, end);
        chosen.completion = end;
        chosen.done = true;
        busyTime += chosen.spec.burstTime;
        currentTime = end;
        ++completed;
    }

    return finalizeResult(name, rt, std::move(timeline), currentTime, busyTime);
}

template <typename BetterFn>
SchedulingResult runPreemptiveTick(const std::string& name,
                                   const std::vector<ProcessSpec>& processes,
                                   BetterFn isBetter) {
    auto rt = initRuntime(processes);
    std::vector<GanttSegment> timeline;
    std::size_t completed = 0;
    int currentTime = 0;
    int busyTime = 0;

    while (completed < rt.size()) {
        int bestIdx = -1;
        for (std::size_t i = 0; i < rt.size(); ++i) {
            if (!rt[i].done && rt[i].spec.arrivalTime <= currentTime) {
                if (bestIdx == -1 || isBetter(rt[i], rt[static_cast<std::size_t>(bestIdx)])) {
                    bestIdx = static_cast<int>(i);
                }
            }
        }

        if (bestIdx == -1) {
            int nextArrival = -1;
            for (const auto& p : rt) {
                if (!p.done && (nextArrival == -1 || p.spec.arrivalTime < nextArrival)) {
                    nextArrival = p.spec.arrivalTime;
                }
            }
            appendGantt(timeline, "IDLE", currentTime, nextArrival);
            currentTime = nextArrival;
            continue;
        }

        auto& chosen = rt[static_cast<std::size_t>(bestIdx)];
        if (chosen.firstStart == -1) {
            chosen.firstStart = currentTime;
        }

        // Advance until either chosen finishes or an earlier-not-yet-arrived process arrives
        int nextEvent = currentTime + chosen.remaining;
        for (const auto& p : rt) {
            if (!p.done && p.spec.arrivalTime > currentTime && p.spec.arrivalTime < nextEvent) {
                nextEvent = p.spec.arrivalTime;
            }
        }

        const int slice = nextEvent - currentTime;
        appendGantt(timeline, chosen.spec.pid, currentTime, nextEvent);
        chosen.remaining -= slice;
        busyTime += slice;
        currentTime = nextEvent;

        if (chosen.remaining == 0) {
            chosen.completion = currentTime;
            chosen.done = true;
            ++completed;
        }
    }

    return finalizeResult(name, rt, std::move(timeline), currentTime, busyTime);
}

} // namespace

SchedulingResult simulateFCFS(const std::vector<ProcessSpec>& processes) {
    return runNonPreemptive("FCFS (First-Come, First-Served)", processes,
                            [](const ProcessRuntime& a, const ProcessRuntime& b) {
                                if (a.spec.arrivalTime != b.spec.arrivalTime) {
                                    return a.spec.arrivalTime < b.spec.arrivalTime;
                                }
                                return a.inputIndex < b.inputIndex;
                            });
}

SchedulingResult simulateSJF(const std::vector<ProcessSpec>& processes, bool preemptive) {
    auto cmp = [](const ProcessRuntime& a, const ProcessRuntime& b) {
        if (a.remaining != b.remaining) {
            return a.remaining < b.remaining;
        }
        if (a.spec.arrivalTime != b.spec.arrivalTime) {
            return a.spec.arrivalTime < b.spec.arrivalTime;
        }
        return a.inputIndex < b.inputIndex;
    };

    if (preemptive) {
        return runPreemptiveTick("SJF Preemptive (SRTF)", processes, cmp);
    }
    return runNonPreemptive("SJF (Non-Preemptive)", processes, cmp);
}

SchedulingResult simulatePriority(const std::vector<ProcessSpec>& processes, bool preemptive) {
    auto cmp = [](const ProcessRuntime& a, const ProcessRuntime& b) {
        if (a.spec.priority != b.spec.priority) {
            return a.spec.priority < b.spec.priority;
        }
        if (a.spec.arrivalTime != b.spec.arrivalTime) {
            return a.spec.arrivalTime < b.spec.arrivalTime;
        }
        return a.inputIndex < b.inputIndex;
    };

    if (preemptive) {
        return runPreemptiveTick("Priority Scheduling (Preemptive)", processes, cmp);
    }
    return runNonPreemptive("Priority Scheduling (Non-Preemptive)", processes, cmp);
}

SchedulingResult simulateRoundRobin(const std::vector<ProcessSpec>& processes, int quantum) {
    if (quantum <= 0) {
        throw std::invalid_argument("Time quantum must be > 0.");
    }
    auto rt = initRuntime(processes);
    std::vector<GanttSegment> timeline;
    std::queue<std::size_t> ready;
    std::size_t nextToArrive = 0;
    std::size_t completed = 0;
    int currentTime = 0;
    int busyTime = 0;

    auto enqueueArrivals = [&]() {
        while (nextToArrive < rt.size() && rt[nextToArrive].spec.arrivalTime <= currentTime) {
            ready.push(nextToArrive);
            ++nextToArrive;
        }
    };

    enqueueArrivals();
    while (completed < rt.size()) {
        if (ready.empty()) {
            const int nextArrival = rt[nextToArrive].spec.arrivalTime;
            appendGantt(timeline, "IDLE", currentTime, nextArrival);
            currentTime = nextArrival;
            enqueueArrivals();
            continue;
        }

        const std::size_t idx = ready.front();
        ready.pop();
        auto& p = rt[idx];
        if (p.firstStart == -1) {
            p.firstStart = currentTime;
        }

        const int slice = std::min(quantum, p.remaining);
        const int end = currentTime + slice;
        appendGantt(timeline, p.spec.pid, currentTime, end);
        p.remaining -= slice;
        busyTime += slice;
        currentTime = end;

        // Newly arrived processes enter ready queue before re-enqueuing current process
        enqueueArrivals();

        if (p.remaining > 0) {
            ready.push(idx);
        } else {
            p.completion = currentTime;
            p.done = true;
            ++completed;
        }
    }

    return finalizeResult("Round Robin (Q=" + std::to_string(quantum) + ")",
                          rt, std::move(timeline), currentTime, busyTime);
}

std::vector<double> predictNextBursts(double alpha,
                                      double initialTau,
                                      const std::vector<int>& actualBursts) {
    if (alpha < 0.0 || alpha > 1.0) {
        throw std::invalid_argument("Alpha must be in [0.0, 1.0].");
    }
    std::vector<double> predictions;
    predictions.reserve(actualBursts.size() + 1);
    double tau = initialTau;
    predictions.push_back(tau);
    for (int actual : actualBursts) {
        tau = alpha * static_cast<double>(actual) + (1.0 - alpha) * tau;
        predictions.push_back(tau);
    }
    return predictions;
}

std::vector<MlfqSlice> simulateMLFQ(const std::vector<ProcessSpec>& processes,
                                    int q0Quantum,
                                    int q1Quantum) {
    if (q0Quantum <= 0 || q1Quantum <= 0) {
        throw std::invalid_argument("MLFQ quantums must be > 0.");
    }
    auto rt = initRuntime(processes);
    std::queue<std::size_t> q[3];
    std::size_t nextToArrive = 0;
    std::size_t completed = 0;
    int currentTime = 0;
    std::vector<MlfqSlice> slices;

    auto enqueueArrivals = [&]() {
        while (nextToArrive < rt.size() && rt[nextToArrive].spec.arrivalTime <= currentTime) {
            q[0].push(nextToArrive);
            ++nextToArrive;
        }
    };

    enqueueArrivals();
    while (completed < rt.size()) {
        int level = -1;
        for (int lvl = 0; lvl < 3; ++lvl) {
            if (!q[lvl].empty()) {
                level = lvl;
                break;
            }
        }
        if (level == -1) {
            currentTime = rt[nextToArrive].spec.arrivalTime;
            enqueueArrivals();
            continue;
        }

        const std::size_t idx = q[level].front();
        q[level].pop();
        auto& p = rt[idx];

        const int quantum = (level == 0) ? q0Quantum : (level == 1 ? q1Quantum : p.remaining);
        const int slice = std::min(quantum, p.remaining);
        const int end = currentTime + slice;
        p.remaining -= slice;

        const bool demoted = (p.remaining > 0 && level < 2);
        slices.push_back({p.spec.pid, level, currentTime, end, demoted});

        currentTime = end;
        enqueueArrivals();

        if (p.remaining == 0) {
            ++completed;
        } else {
            const int nextLevel = (level < 2) ? (level + 1) : 2;
            q[nextLevel].push(idx);
        }
    }
    return slices;
}

} // namespace osim::cpu
