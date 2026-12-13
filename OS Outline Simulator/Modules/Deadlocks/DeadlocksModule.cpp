#include "Modules/Deadlocks/DeadlocksModule.h"

#include <iostream>
#include <sstream>
#include <vector>

#include "Common/ConsoleUI.h"
#include "Common/InputUtils.h"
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

void showPendingPhase4() {
    ui::printWarning("Resource Allocation Graph demo and deadlock theory will be added in Phase 4.");
    ui::pauseForEnter();
}

} // namespace

void runMenu() {
    const std::vector<ui::MenuOption> options = {
        {"Banker's Algorithm Simulator (Safety + Resource Request)", "SIM", runBankersSimulator},
        {"Resource Allocation Graph (RAG) Cycle Detector (Phase 4)", "DEMO", showPendingPhase4},
        {"Explore Theory & Diagrams (Phase 4)", "THEORY", showPendingPhase4}
    };
    ui::runMenuLoop("Module 4: Deadlock Management",
                    "Main Menu > Module 4",
                    options);
}

} // namespace osim::deadlock
