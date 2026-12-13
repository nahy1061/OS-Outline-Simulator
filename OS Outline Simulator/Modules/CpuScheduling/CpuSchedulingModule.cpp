#include "Modules/CpuScheduling/CpuSchedulingModule.h"

#include "Common/ConsoleUI.h"

namespace osim::cpu {

namespace {
void showPendingPhase3() {
    osim::ui::printWarning("CPU Scheduling simulations will be implemented in Phase 3.");
    osim::ui::pauseForEnter();
}
} // namespace

void runMenu() {
    const std::vector<osim::ui::MenuOption> options = {
        {"FCFS, SJF, Priority & Round Robin Simulator (Phase 3)", "SIM", showPendingPhase3},
        {"SJF Next-Burst Predictor & MLFQ Demo (Phase 4)", "DEMO", showPendingPhase3},
        {"Explore Theory & Diagrams (Phase 4)", "THEORY", showPendingPhase3}
    };
    osim::ui::runMenuLoop("Module 2: CPU Scheduling",
                          "Main Menu > Module 2",
                          options);
}

} // namespace osim::cpu
