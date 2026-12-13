#include "Modules/Deadlocks/DeadlocksModule.h"

#include <iostream>
#include <sstream>
#include <vector>

#include "Common/ConsoleUI.h"
#include "Common/InputUtils.h"
#include "Common/TheoryViewer.h"
#include "Modules/Deadlocks/BankersAlgorithm.h"

namespace osim::deadlock {

namespace {

std::string formatVec(const std::vector<int>& v) {
    std::ostringstream oss;
    oss << "(";
    for (std::size_t i = 0; i < v.size(); ++i) {
        if (i > 0) {
            oss << " ";
        }
        oss << v[i];
    }
    oss << ")";
    return oss.str();
}

BankerState getClassicSafePreset() {
    BankerState s;
    s.numProcesses = 5;
    s.numResources = 3;
    s.allocation = {
        {0, 1, 0},
        {2, 0, 0},
        {3, 0, 2},
        {2, 1, 1},
        {0, 0, 2}
    };
    s.maxNeed = {
        {7, 5, 3},
        {3, 2, 2},
        {9, 0, 2},
        {2, 2, 2},
        {4, 3, 3}
    };
    s.available = {3, 3, 2};
    return s;
}

BankerState getUnsafePreset() {
    BankerState s;
    s.numProcesses = 3;
    s.numResources = 2;
    s.allocation = {
        {2, 0},
        {1, 2},
        {1, 1}
    };
    s.maxNeed = {
        {4, 2},
        {3, 3},
        {3, 3}
    };
    s.available = {1, 0};
    return s;
}

bool readCustomBankerState(BankerState& outState) {
    int n = 0;
    int m = 0;
    if (!input::readInt("Number of processes (1-10): ", 1, 10, n)) {
        return false;
    }
    if (!input::readInt("Number of resource types (1-6): ", 1, 6, m)) {
        return false;
    }

    BankerState s;
    s.numProcesses = n;
    s.numResources = m;
    s.allocation.resize(static_cast<std::size_t>(n));
    s.maxNeed.resize(static_cast<std::size_t>(n));

    std::cout << "\nEnter Allocation Matrix (" << m << " integers per process):\n";
    for (int i = 0; i < n; ++i) {
        if (!input::readIntList("  P" + std::to_string(i) + " Allocation: ", 0, 1000,
                                static_cast<std::size_t>(m), static_cast<std::size_t>(m),
                                s.allocation[static_cast<std::size_t>(i)])) {
            return false;
        }
    }

    std::cout << "\nEnter Max Matrix (" << m << " integers per process):\n";
    for (int i = 0; i < n; ++i) {
        if (!input::readIntList("  P" + std::to_string(i) + " Max: ", 0, 1000,
                                static_cast<std::size_t>(m), static_cast<std::size_t>(m),
                                s.maxNeed[static_cast<std::size_t>(i)])) {
            return false;
        }
    }

    if (!input::readIntList("\nEnter Available vector (" + std::to_string(m) + " integers): ",
                            0, 1000, static_cast<std::size_t>(m), static_cast<std::size_t>(m),
                            s.available)) {
        return false;
    }

    std::string err;
    if (!validateBankerState(s, err)) {
        ui::printError(err);
        return false;
    }

    outState = std::move(s);
    return true;
}

void displayStateMatrices(const BankerState& state) {
    const auto need = computeNeed(state);
    std::vector<std::vector<std::string>> rows;
    rows.reserve(static_cast<std::size_t>(state.numProcesses));
    for (int i = 0; i < state.numProcesses; ++i) {
        const auto idx = static_cast<std::size_t>(i);
        rows.push_back({
            "P" + std::to_string(i),
            formatVec(state.allocation[idx]),
            formatVec(state.maxNeed[idx]),
            formatVec(need[idx])
        });
    }
    ui::printTable({"Process", "Allocation", "Max", "Need (Max - Alloc)"}, rows);
    std::cout << "  Available Resources: " << ui::colorize(formatVec(state.available), ui::Color::Cyan) << "\n";
}

void displaySafetyResult(const SafetyResult& res) {
    std::cout << "\n" << ui::colorize("[Safety Algorithm Execution Trace]", ui::Color::Yellow) << "\n";
    if (!res.trace.empty()) {
        std::vector<std::vector<std::string>> rows;
        for (std::size_t k = 0; k < res.trace.size(); ++k) {
            const auto& step = res.trace[k];
            rows.push_back({
                std::to_string(k + 1),
                "P" + std::to_string(step.processIndex),
                formatVec(step.workBefore),
                formatVec(step.need),
                formatVec(step.workAfter)
            });
        }
        ui::printTable({"Step", "Process", "Work (Before)", "Need", "Work (After)"}, rows);
    }

    if (res.isSafe) {
        ui::printSuccess(res.message);
    } else {
        ui::printError(res.message);
    }
}

void runBankersSimulator() {
    ui::clearScreen();
    ui::printSectionHeader("Banker's Algorithm Simulator", "Main Menu > Module 4 > Banker's Algorithm");

    std::cout << "Select Initial State:\n";
    std::cout << "  [1] Textbook Safe Preset (5 Processes, 3 Resources: A,B,C)\n";
    std::cout << "  [2] Unsafe State Preset (3 Processes, 2 Resources)\n";
    std::cout << "  [3] Enter Custom Matrices\n";

    int choice = 1;
    if (!input::readInt("Choice (1-3): ", 1, 3, choice)) {
        return;
    }

    BankerState state;
    if (choice == 1) {
        state = getClassicSafePreset();
    } else if (choice == 2) {
        state = getUnsafePreset();
    } else {
        if (!readCustomBankerState(state)) {
            ui::pauseForEnter();
            return;
        }
    }

    while (true) {
        std::cout << "\n";
        displayStateMatrices(state);
        const SafetyResult safety = runSafetyAlgorithm(state);
        displaySafetyResult(safety);

        bool testRequest = false;
        if (!input::readYesNo("\nTest a dynamic Resource Request? (y/n): ", testRequest)) {
            return;
        }
        if (!testRequest) {
            break;
        }

        int pid = 0;
        if (!input::readInt("Requesting process index (0-" + std::to_string(state.numProcesses - 1) + "): ",
                            0, state.numProcesses - 1, pid)) {
            return;
        }
        std::vector<int> req;
        if (!input::readIntList("Request vector (" + std::to_string(state.numResources) + " integers): ",
                                0, 1000, static_cast<std::size_t>(state.numResources),
                                static_cast<std::size_t>(state.numResources), req)) {
            return;
        }

        BankerState nextState;
        const auto reqRes = evaluateResourceRequest(state, pid, req, nextState);
        if (reqRes.granted) {
            ui::printSuccess(reqRes.reason);
            displaySafetyResult(reqRes.safetyCheck);
            bool commit = false;
            if (!input::readYesNo("Apply this granted allocation to current state? (y/n): ", commit)) {
                return;
            }
            if (commit) {
                state = std::move(nextState);
            }
        } else {
            ui::printError(reqRes.reason);
        }
    }
}

struct RagGraph {
    int numProcesses = 0;
    int numResources = 0;
    std::vector<int> resourceInstances;
    std::vector<std::pair<int, int>> requestEdges;    // P -> R
    std::vector<std::pair<int, int>> assignmentEdges; // R -> P
};

bool dfsFindCycle(int u,
                  const std::vector<std::vector<int>>& adj,
                  std::vector<int>& color,
                  std::vector<int>& parent,
                  std::vector<int>& outCycle) {
    color[static_cast<std::size_t>(u)] = 1; // visiting
    for (int v : adj[static_cast<std::size_t>(u)]) {
        if (color[static_cast<std::size_t>(v)] == 1) {
            outCycle.clear();
            outCycle.push_back(v);
            int cur = u;
            while (cur != v && cur != -1) {
                outCycle.push_back(cur);
                cur = parent[static_cast<std::size_t>(cur)];
            }
            outCycle.push_back(v);
            std::reverse(outCycle.begin(), outCycle.end());
            return true;
        }
        if (color[static_cast<std::size_t>(v)] == 0) {
            parent[static_cast<std::size_t>(v)] = u;
            if (dfsFindCycle(v, adj, color, parent, outCycle)) {
                return true;
            }
        }
    }
    color[static_cast<std::size_t>(u)] = 2; // visited
    return false;
}

void runRagDemo() {
    ui::clearScreen();
    ui::printSectionHeader("Holt Resource Allocation Graph (RAG) Demo",
                           "Main Menu > Module 4 > RAG Cycle Detector");

    std::cout << "Select Scenario:\n";
    std::cout << "  [1] Single-Instance Deadlock Cycle (P1->R1->P2->R3->P3->R2->P1)\n";
    std::cout << "  [2] Cycle Without Deadlock (Multi-instance R1 & R2, P2/P4 can release)\n";
    std::cout << "  [3] Acyclic Safe Graph (No cycle)\n";
    std::cout << "  [4] Build Custom Graph\n";

    int choice = 1;
    if (!input::readInt("Choice (1-4): ", 1, 4, choice)) {
        return;
    }

    RagGraph g;
    if (choice == 1) {
        g.numProcesses = 3;
        g.numResources = 3;
        g.resourceInstances = {1, 1, 1};
        g.requestEdges = {{0, 0}, {1, 2}, {2, 1}};    // P1->R1, P2->R3, P3->R2
        g.assignmentEdges = {{0, 1}, {2, 2}, {1, 0}}; // R1->P2, R3->P3, R2->P1
    } else if (choice == 2) {
        g.numProcesses = 4;
        g.numResources = 2;
        g.resourceInstances = {2, 2};
        g.requestEdges = {{0, 0}, {2, 1}};            // P1->R1, P3->R2
        g.assignmentEdges = {{0, 1}, {0, 2}, {1, 0}, {1, 3}}; // R1->P2,P3 ; R2->P1,P4
    } else if (choice == 3) {
        g.numProcesses = 3;
        g.numResources = 2;
        g.resourceInstances = {1, 1};
        g.requestEdges = {{0, 0}, {1, 1}};
        g.assignmentEdges = {{0, 1}};
    } else {
        if (!input::readInt("Number of processes (2-6): ", 2, 6, g.numProcesses)) return;
        if (!input::readInt("Number of resource types (1-6): ", 1, 6, g.numResources)) return;
        if (!input::readIntList("Instances per resource R1..R" + std::to_string(g.numResources) + ": ",
                                1, 10, static_cast<std::size_t>(g.numResources),
                                static_cast<std::size_t>(g.numResources), g.resourceInstances)) {
            return;
        }
        int reqCount = 0;
        if (!input::readInt("Number of Request edges P -> R (0-12): ", 0, 12, reqCount)) return;
        for (int i = 0; i < reqCount; ++i) {
            int p = 1, r = 1;
            if (!input::readInt("  Edge " + std::to_string(i + 1) + " Process (1-" +
                                std::to_string(g.numProcesses) + "): ", 1, g.numProcesses, p)) return;
            if (!input::readInt("  Edge " + std::to_string(i + 1) + " Resource (1-" +
                                std::to_string(g.numResources) + "): ", 1, g.numResources, r)) return;
            g.requestEdges.push_back({p - 1, r - 1});
        }
        int assignCount = 0;
        if (!input::readInt("Number of Assignment edges R -> P (0-12): ", 0, 12, assignCount)) return;
        for (int i = 0; i < assignCount; ++i) {
            int r = 1, p = 1;
            if (!input::readInt("  Edge " + std::to_string(i + 1) + " Resource (1-" +
                                std::to_string(g.numResources) + "): ", 1, g.numResources, r)) return;
            if (!input::readInt("  Edge " + std::to_string(i + 1) + " Process (1-" +
                                std::to_string(g.numProcesses) + "): ", 1, g.numProcesses, p)) return;
            g.assignmentEdges.push_back({r - 1, p - 1});
        }
    }

    auto nodeLabel = [&](int id) {
        if (id < g.numProcesses) {
            return "P" + std::to_string(id + 1);
        }
        return "R" + std::to_string(id - g.numProcesses + 1);
    };

    const int totalNodes = g.numProcesses + g.numResources;
    std::vector<std::vector<int>> adj(static_cast<std::size_t>(totalNodes));
    for (const auto& e : g.requestEdges) {
        adj[static_cast<std::size_t>(e.first)].push_back(g.numProcesses + e.second);
    }
    for (const auto& e : g.assignmentEdges) {
        adj[static_cast<std::size_t>(g.numProcesses + e.first)].push_back(e.second);
    }

    std::cout << "\n" << ui::colorize("[Resource Allocation Graph Edges]", ui::Color::Yellow) << "\n";
    for (const auto& e : g.requestEdges) {
        std::cout << "  P" << (e.first + 1) << " --(requests)--> R" << (e.second + 1) << "\n";
    }
    for (const auto& e : g.assignmentEdges) {
        std::cout << "  R" << (e.first + 1) << " --(held by)---> P" << (e.second + 1) << "\n";
    }

    std::vector<int> color(static_cast<std::size_t>(totalNodes), 0);
    std::vector<int> parent(static_cast<std::size_t>(totalNodes), -1);
    std::vector<int> cycle;
    bool hasCycle = false;
    for (int i = 0; i < totalNodes; ++i) {
        if (color[static_cast<std::size_t>(i)] == 0 &&
            dfsFindCycle(i, adj, color, parent, cycle)) {
            hasCycle = true;
            break;
        }
    }

    bool allSingleInstance = true;
    for (int inst : g.resourceInstances) {
        if (inst > 1) {
            allSingleInstance = false;
            break;
        }
    }

    std::cout << "\n";
    if (!hasCycle) {
        ui::printSuccess("No cycle detected in RAG -> System is guaranteed DEADLOCK-FREE.");
    } else {
        std::ostringstream path;
        for (std::size_t i = 0; i < cycle.size(); ++i) {
            if (i > 0) path << " -> ";
            path << nodeLabel(cycle[i]);
        }
        ui::printWarning("Cycle detected: " + path.str());
        if (allSingleInstance) {
            ui::printError("All resources are single-instance -> DEADLOCK EXISTS!");
        } else {
            ui::printInfo("Multi-instance resources present -> Cycle is NECESSARY but NOT SUFFICIENT for deadlock "
                          "(check if an unblocked holder can finish & release).");
        }
    }
    ui::pauseForEnter();
}

void runDeadlockTheory() {
    const std::vector<theory::TheoryTopic> topics = {
        {
            "Deadlock Characterization & Coffman Conditions",
            "Theory Week 9 | Ch. 7",
            "A deadlock occurs when a set of blocked processes each holds a resource and waits "
            "to acquire a resource held by another process in the set.",
            {
                "1. Mutual Exclusion: At least one resource must be held in non-sharable mode.",
                "2. Hold and Wait: A process holds at least one resource while waiting for others.",
                "3. No Preemption: Resources cannot be forcibly taken; only released voluntarily.",
                "4. Circular Wait: A closed chain P0 -> P1 -> ... -> Pn -> P0 of waiting processes exists."
            },
            "Thread A locks Mutex1 then waits for Mutex2, while Thread B locks Mutex2 then waits for Mutex1.",
            "  [P1] --holds--> (R1) <--wants-- [P2]\n"
            "  [P1] --wants--> (R2) <--holds-- [P2]   (Circular Wait!)"
        },
        {
            "Holt Resource Allocation Graphs (RAG) & Trajectories",
            "Theory Week 10-11 | Ch. 7",
            "A directed graph G=(V,E) with process vertices P and resource vertices R models resource allocation. "
            "Resource trajectories plot joint execution progress of two processes across critical resource zones.",
            {
                "Request Edge (P_i -> R_j): Process P_i awaits an instance of R_j.",
                "Assignment Edge (R_j -> P_i): An instance of R_j is allocated to P_i.",
                "No cycle => No deadlock. Cycle + single-instance resources => Deadlock.",
                "Resource Trajectories show 'unsafe' regions where entering guarantees entering an inevitable deadlock box."
            },
            "In a 2-process resource trajectory plane (I1..I4 vs I5..I8), the rectangle where both need printer & plotter is forbidden, and the corner leading into it is the unsafe region.",
            "  Resource Trajectory (Process A horizontal, Process B vertical):\n"
            "   B ^   +----------+\n"
            "     |   |Forbidden |  (Both hold mutual resources)\n"
            "     |   +----------+\n"
            "     | [Unsafe] ^\n"
            "     +-----------------> A"
        },
        {
            "Prevention, Avoidance (Banker's), Detection & Recovery",
            "Theory Week 10-11 | Ch. 7",
            "Operating systems handle deadlocks via Prevention (break one Coffman condition), "
            "Avoidance (check safe states dynamically), or Detection & Recovery.",
            {
                "Prevention: Disallow Hold & Wait (request all upfront), allow Preemption, or impose strict global resource ordering (breaks Circular Wait).",
                "Avoidance: Banker's Algorithm requires a priori Max claims and grants requests only if a safe sequence remains.",
                "Detection & Recovery: Run Wait-For Graph / matrix detection periodically; recover via process termination or resource preemption (with rollback)."
            },
            "Enforcing lock hierarchy (always lock Mutex1 before Mutex2) prevents circular wait with zero runtime Banker's overhead.",
            "  Strategy Spectrum: [Ignore (Ostrich)] <--> [Detect & Recover] <--> [Avoid (Banker)] <--> [Prevent]"
        }
    };
    theory::runTheoryBrowser("Module 4: Deadlock Management",
                             "Main Menu > Module 4 > Theory",
                             topics);
}

} // namespace

void runMenu() {
    const std::vector<ui::MenuOption> options = {
        {"Banker's Algorithm Simulator (Safety + Resource Request)", "SIM", runBankersSimulator},
        {"Resource Allocation Graph (RAG) Cycle Detector", "DEMO", runRagDemo},
        {"Explore Theory & Diagrams (Weeks 9-11)", "THEORY", runDeadlockTheory}
    };
    ui::runMenuLoop("Module 4: Deadlock Management",
                    "Main Menu > Module 4",
                    options);
}

} // namespace osim::deadlock
