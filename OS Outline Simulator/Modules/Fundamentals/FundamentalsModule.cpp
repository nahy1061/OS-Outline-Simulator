#include "Modules/Fundamentals/FundamentalsModule.h"

#include "Common/ConsoleUI.h"

namespace osim::fundamentals {

namespace {
void showPendingPhase4() {
    osim::ui::printWarning("Module 1 simulations and theory will be implemented in Phase 4.");
    osim::ui::pauseForEnter();
}
} // namespace

void runMenu() {
    const std::vector<osim::ui::MenuOption> options = {
        {"Process State & PCB Lifecycle Demo (Phase 4)", "DEMO", showPendingPhase4},
        {"IPC Simulation: Message Passing & Shared Memory (Phase 4)", "DEMO", showPendingPhase4},
        {"Explore Theory & Diagrams (Phase 4)", "THEORY", showPendingPhase4}
    };
    osim::ui::runMenuLoop("Module 1: OS Fundamentals & Process Management",
                          "Main Menu > Module 1",
                          options);
}

} // namespace osim::fundamentals
