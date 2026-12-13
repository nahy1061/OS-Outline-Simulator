#include "Modules/CpuScheduling/CpuSchedulingModule.h"

#include <iomanip>
#include <iostream>
#include <sstream>
#include <vector>

#include "Common/ConsoleUI.h"
#include "Common/InputUtils.h"
#include "Modules/CpuScheduling/SchedulingAlgorithms.h"

namespace osim::cpu {

namespace {

std::string fmtDouble(double val) {
    std::ostringstream oss;
    oss << std::fixed << std::setprecision(2) << val;
    return oss.str();
}

std::vector<ProcessSpec> getSamplePreset() {
    return {
        {"P1", 0, 8, 3},
        {"P2", 1, 4, 1},
        {"P3", 2, 9, 4},
        {"P4", 3, 5, 2}
    };
}

bool acquireProcesses(std::vector<ProcessSpec>& outProcesses) {
    std::cout << "\n  [1] Use Sample Preset (P1..P4)\n";
    std::cout << "  [2] Enter Custom Processes\n";
    int mode = 1;
    if (!input::readInt("Select input mode (1-2): ", 1, 2, mode)) {
        return false;
    }
    if (mode == 1) {
        outProcesses = getSamplePreset();
        return true;
    }

    int count = 0;
    if (!input::readInt("Number of processes (1-12): ", 1, 12, count)) {
        return false;
    }

    outProcesses.clear();
    outProcesses.reserve(static_cast<std::size_t>(count));
    for (int i = 0; i < count; ++i) {
        std::cout << "\n--- Process " << (i + 1) << " ---\n";
        std::string pid;
        int at = 0;
        int bt = 1;
        int prio = 1;
        if (!input::readNonEmptyString("  PID (e.g. P" + std::to_string(i + 1) + "): ", pid)) {
            return false;
        }
        if (!input::readInt("  Arrival Time (>= 0): ", 0, 1000, at)) {
            return false;
        }
        if (!input::readInt("  Burst Time (1-500): ", 1, 500, bt)) {
            return false;
        }
        if (!input::readInt("  Priority (1-100, lower = higher priority): ", 1, 100, prio)) {
            return false;
        }
        outProcesses.push_back({pid, at, bt, prio});
    }
    return true;
}

void printGanttChart(const std::vector<GanttSegment>& timeline) {
    std::cout << "\n" << ui::colorize("[Gantt Chart]", ui::Color::Yellow) << "\n";
    if (timeline.empty()) {
        std::cout << "  (empty)\n";
        return;
    }

    // Chunk into lines of up to 8 segments for clean 80-column console display
    constexpr std::size_t maxPerRow = 8;
    for (std::size_t start = 0; start < timeline.size(); start += maxPerRow) {
        const std::size_t end = std::min(timeline.size(), start + maxPerRow);

        std::string top = "  +";
        std::string mid = "  |";
        std::string bot = "  " + std::to_string(timeline[start].startTime);

        for (std::size_t i = start; i < end; ++i) {
            const auto& seg = timeline[i];
            const std::size_t width = std::max<std::size_t>(seg.pid.size() + 2, 6);
            top += std::string(width, '-') + "+";

            const std::size_t leftPad = (width - seg.pid.size()) / 2;
            const std::size_t rightPad = width - seg.pid.size() - leftPad;
            mid += std::string(leftPad, ' ') + seg.pid + std::string(rightPad, ' ') + "|";

            const std::string endStr = std::to_string(seg.endTime);
            const std::size_t gap = (width + 1 > endStr.size()) ? (width + 1 - endStr.size()) : 1;
            bot += std::string(gap, ' ') + endStr;
        }

        std::cout << top << "\n" << mid << "\n" << top << "\n" << bot << "\n";
    }
}

void renderSchedulingResult(const SchedulingResult& res) {
    std::cout << "\n" << ui::colorize("Algorithm: " + res.algorithmName, ui::Color::Cyan) << "\n";
    printGanttChart(res.timeline);

    std::cout << "\n" << ui::colorize("[Process Metrics]", ui::Color::Yellow) << "\n";
    const std::vector<std::string> headers = {"PID", "AT", "BT", "Prio", "CT", "TAT", "WT", "RT"};
    const std::vector<bool> align = {false, true, true, true, true, true, true, true};
    std::vector<std::vector<std::string>> rows;
    rows.reserve(res.processes.size());

    for (const auto& p : res.processes) {
        rows.push_back({
            p.pid,
            std::to_string(p.arrivalTime),
            std::to_string(p.burstTime),
            std::to_string(p.priority),
            std::to_string(p.completionTime),
            std::to_string(p.turnaroundTime),
            std::to_string(p.waitingTime),
            std::to_string(p.responseTime)
        });
    }
    ui::printTable(headers, rows, align);

    std::cout << "  Average Turnaround Time : " << fmtDouble(res.avgTurnaroundTime) << "\n";
    std::cout << "  Average Waiting Time    : " << fmtDouble(res.avgWaitingTime) << "\n";
    std::cout << "  Average Response Time   : " << fmtDouble(res.avgResponseTime) << "\n";
    std::cout << "  CPU Utilization         : " << fmtDouble(res.cpuUtilization) << " %\n";
    std::cout << "  Throughput              : " << fmtDouble(res.throughput) << " proc/unit\n";
}

void runSingleSchedulingSim() {
    ui::clearScreen();
    ui::printSectionHeader("CPU Scheduling Simulator", "Main Menu > Module 2 > Simulator");

    std::vector<ProcessSpec> processes;
    if (!acquireProcesses(processes)) {
        return;
    }

    std::cout << "\nSelect Scheduling Algorithm:\n";
    std::cout << "  [1] FCFS (First-Come, First-Served)\n";
    std::cout << "  [2] SJF (Non-Preemptive)\n";
    std::cout << "  [3] SJF Preemptive (SRTF)\n";
    std::cout << "  [4] Priority Scheduling (Non-Preemptive)\n";
    std::cout << "  [5] Priority Scheduling (Preemptive)\n";
    std::cout << "  [6] Round Robin (RR)\n";
    std::cout << "  [7] Compare All Algorithms\n";

    int algo = 1;
    if (!input::readInt("Choice (1-7): ", 1, 7, algo)) {
        return;
    }

    int quantum = 2;
    if (algo == 6 || algo == 7) {
        if (!input::readInt("Enter Round Robin Time Quantum (1-100): ", 1, 100, quantum)) {
            return;
        }
    }

    if (algo == 7) {
        const std::vector<SchedulingResult> results = {
            simulateFCFS(processes),
            simulateSJF(processes, false),
            simulateSJF(processes, true),
            simulatePriority(processes, false),
            simulatePriority(processes, true),
            simulateRoundRobin(processes, quantum)
        };

        std::vector<std::vector<std::string>> rows;
        for (const auto& r : results) {
            rows.push_back({
                r.algorithmName,
                fmtDouble(r.avgWaitingTime),
                fmtDouble(r.avgTurnaroundTime),
                fmtDouble(r.avgResponseTime),
                fmtDouble(r.cpuUtilization) + "%"
            });
        }
        std::cout << "\n";
        ui::printTable({"Algorithm", "Avg WT", "Avg TAT", "Avg RT", "CPU Util"},
                       rows, {false, true, true, true, true});
    } else {
        SchedulingResult res;
        switch (algo) {
            case 1: res = simulateFCFS(processes); break;
            case 2: res = simulateSJF(processes, false); break;
            case 3: res = simulateSJF(processes, true); break;
            case 4: res = simulatePriority(processes, false); break;
            case 5: res = simulatePriority(processes, true); break;
            case 6: res = simulateRoundRobin(processes, quantum); break;
            default: return;
        }
        renderSchedulingResult(res);
    }

    ui::pauseForEnter();
}

void showPendingPhase4() {
    ui::printWarning("Burst prediction, MLFQ demo, and theory content will be added in Phase 4.");
    ui::pauseForEnter();
}

} // namespace

void runMenu() {
    const std::vector<ui::MenuOption> options = {
        {"FCFS, SJF/SRTF, Priority & Round Robin Simulator", "SIM", runSingleSchedulingSim},
        {"SJF Next-Burst Predictor & MLFQ Demo (Phase 4)", "DEMO", showPendingPhase4},
        {"Explore Theory & Diagrams (Phase 4)", "THEORY", showPendingPhase4}
    };
    ui::runMenuLoop("Module 2: CPU Scheduling",
                    "Main Menu > Module 2",
                    options);
}

} // namespace osim::cpu
