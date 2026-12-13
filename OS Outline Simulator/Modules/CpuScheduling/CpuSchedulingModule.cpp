#include "Modules/CpuScheduling/CpuSchedulingModule.h"

#include <iomanip>
#include <iostream>
#include <sstream>
#include <vector>

#include "Common/ConsoleUI.h"
#include "Common/InputUtils.h"
#include "Common/TheoryViewer.h"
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

void runBurstAndMlfqDemo() {
    ui::clearScreen();
    ui::printSectionHeader("SJF Next-Burst Predictor & MLFQ Demo",
                           "Main Menu > Module 2 > Demos");

    std::cout << "  [1] SJF Next-Burst Exponential Averaging Calculator\n";
    std::cout << "  [2] Multilevel Feedback Queue (MLFQ) Demotion Trace\n";
    int choice = 1;
    if (!input::readInt("Choice (1-2): ", 1, 2, choice)) {
        return;
    }

    if (choice == 1) {
        double alpha = 0.5;
        double tau0 = 10.0;
        std::vector<int> actuals = {6, 4, 6, 4, 13, 13, 13};
        bool usePreset = true;
        if (!input::readYesNo("Use textbook preset (alpha=0.5, tau0=10, bursts=[6 4 6 4 13 13 13])? (y/n): ",
                              usePreset)) {
            return;
        }
        if (!usePreset) {
            if (!input::readDouble("Alpha (0.0 - 1.0): ", 0.0, 1.0, alpha)) return;
            if (!input::readDouble("Initial estimate tau_0 (1 - 500): ", 1.0, 500.0, tau0)) return;
            if (!input::readIntList("Observed CPU bursts (1-15 integers): ", 1, 500, 1, 15, actuals)) return;
        }

        const auto taus = predictNextBursts(alpha, tau0, actuals);
        std::vector<std::vector<std::string>> rows;
        for (std::size_t i = 0; i < actuals.size(); ++i) {
            rows.push_back({
                "n=" + std::to_string(i),
                fmtDouble(taus[i]),
                std::to_string(actuals[i]),
                fmtDouble(taus[i + 1])
            });
        }
        std::cout << "\nFormula: tau_{n+1} = alpha * t_n + (1 - alpha) * tau_n\n";
        ui::printTable({"Step", "Prior Est (tau_n)", "Actual (t_n)", "Next Est (tau_{n+1})"},
                       rows, {false, true, true, true});
    } else {
        const std::vector<ProcessSpec> procs = {
            {"P1 (CPU-bound)", 0, 10, 1},
            {"P2 (Interactive)", 1, 2, 1},
            {"P3 (Medium)", 2, 5, 1}
        };
        const auto slices = simulateMLFQ(procs, 2, 4);
        std::vector<std::vector<std::string>> rows;
        for (const auto& s : slices) {
            rows.push_back({
                s.pid,
                "Q" + std::to_string(s.queueLevel),
                std::to_string(s.startTime) + " -> " + std::to_string(s.endTime),
                s.demoted ? ("Demoted to Q" + std::to_string(s.queueLevel + 1)) : "Completed / Q2"
            });
        }
        std::cout << "\nQueues: Q0 (RR, q=2) -> Q1 (RR, q=4) -> Q2 (FCFS)\n";
        ui::printTable({"Process", "Queue", "Time Window", "Outcome"}, rows);
    }

    ui::pauseForEnter();
}

void runCpuTheory() {
    const std::vector<theory::TheoryTopic> topics = {
        {
            "CPU Scheduling Objectives & Criteria",
            "Theory Week 5 | Ch. 5",
            "CPU scheduling decides which READY process gets the CPU core to maximize utilization "
            "and responsiveness in multiprogrammed systems.",
            {
                "CPU Utilization: Keep CPU as busy as possible (typically 40%-90%).",
                "Throughput: Number of processes completed per unit time.",
                "Turnaround Time (TAT = Completion - Arrival): Total time from submission to completion.",
                "Waiting Time (WT = TAT - Burst): Total time spent waiting in the ready queue.",
                "Response Time: Time from submission until first CPU response (critical for interactive systems)."
            },
            "Non-preemptive scheduling holds the CPU until exit or I/O wait; preemptive scheduling allows interruption via timer or higher-priority arrival.",
            "  [Ready Queue] ---> [Short-Term Scheduler] ---> [CPU Core]\n"
            "       ^                                             |\n"
            "       +----------- Preemption / Time Slice ---------+ "
        },
        {
            "FCFS, SJF, Priority & Round Robin Comparison",
            "Theory Week 6 | Ch. 5",
            "Each scheduling algorithm optimizes different criteria and carries distinct trade-offs.",
            {
                "FCFS: Simple FIFO queue; non-preemptive; suffers from Convoy Effect when a long burst precedes short ones.",
                "SJF / SRTF: Provably minimum average waiting time, but requires predicting next CPU burst via exponential averaging.",
                "Priority Scheduling: Selects lowest priority number (or highest rank); may cause starvation, mitigated by Aging.",
                "Round Robin (RR): Preemptive FCFS with fixed time quantum q; small q increases context switches, large q degenerates to FCFS."
            },
            "If burst lengths are (24, 3, 3) arriving at t=0: FCFS avg WT = (0+24+27)/3 = 17.0, whereas SJF avg WT = (0+3+6)/3 = 3.0.",
            "  Convoy Effect (FCFS): |        P1 (24)        |P2|P3|\n"
            "  SJF Optimal Order   : |P2|P3|        P1 (24)        |"
        },
        {
            "Multilevel Queue (MLQ), MLFQ & Processor Scheduling",
            "Theory Week 7 | Ch. 5 (Sec 5.5)",
            "Multilevel queues partition the ready queue by process type; Multilevel Feedback Queues (MLFQ) "
            "allow processes to move dynamically between queues based on CPU behavior.",
            {
                "MLQ: Fixed priority queues (e.g., Foreground RR vs Background FCFS).",
                "MLFQ: New jobs start in highest queue; CPU-bound jobs that use full quantums demote downward; Aging promotes starving jobs upward.",
                "Processor Scheduling (Sec 5.5): Asymmetric vs Symmetric Multiprocessing (SMP), processor affinity (soft/hard), and load balancing (push/pull migration)."
            },
            "Interactive jobs finish quickly inside Q0 (q=2), while long batch computations sink to Q2 (FCFS).",
            "  [Q0: RR q=2] ---> (quantum used) ---> [Q1: RR q=4] ---> [Q2: FCFS]"
        }
    };
    theory::runTheoryBrowser("Module 2: CPU Scheduling",
                             "Main Menu > Module 2 > Theory",
                             topics);
}

} // namespace

void runMenu() {
    const std::vector<ui::MenuOption> options = {
        {"FCFS, SJF/SRTF, Priority & Round Robin Simulator", "SIM", runSingleSchedulingSim},
        {"SJF Next-Burst Predictor & MLFQ Demo", "DEMO", runBurstAndMlfqDemo},
        {"Explore Theory & Diagrams (Weeks 5-7)", "THEORY", runCpuTheory}
    };
    ui::runMenuLoop("Module 2: CPU Scheduling",
                    "Main Menu > Module 2",
                    options);
}

} // namespace osim::cpu
