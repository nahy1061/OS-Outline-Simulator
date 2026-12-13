#include "Modules/Deadlocks/DeadlocksModule.h"

#include "Common/ConsoleUI.h"

namespace osim::deadlock {

namespace {
void showPendingPhase3() {
    osim::ui::printWarning("Deadlock Management simulations will be implemented in Phase 3 & 4.");
    osim::ui::pauseForEnter();
}
} // namespace

void runMenu() {
    const std::vector<osim::ui::MenuOption> options = {
        {"Banker's Algorithm Simulator (Phase 3)", "SIM", showPendingPhase3},
        {"Resource Allocation Graph (RAG) Cycle Detector (Phase 4)", "DEMO", showPendingPhase3},
        {"Explore Theory & Diagrams (Phase 4)", "THEORY", showPendingPhase3}
    };
    osim::ui::runMenuLoop("Module 4: Deadlock Management",
                          "Main Menu > Module 4",
                          options);
}

} // namespace osim::deadlock
