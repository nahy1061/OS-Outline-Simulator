#include "Modules/Synchronization/SynchronizationModule.h"

#include "Common/ConsoleUI.h"

namespace osim::sync {

namespace {
void showPendingPhase4() {
    osim::ui::printWarning("Process Synchronization demos and theory will be implemented in Phase 4.");
    osim::ui::pauseForEnter();
}
} // namespace

void runMenu() {
    const std::vector<osim::ui::MenuOption> options = {
        {"Peterson's Algorithm Step-by-Step Demo (Phase 4)", "DEMO", showPendingPhase4},
        {"Bounded-Buffer (Producer-Consumer) Simulator (Phase 4)", "DEMO", showPendingPhase4},
        {"Dining Philosophers Simulator (Phase 4)", "DEMO", showPendingPhase4},
        {"Explore Theory & Diagrams (Phase 4)", "THEORY", showPendingPhase4}
    };
    osim::ui::runMenuLoop("Module 3: Process Synchronization",
                          "Main Menu > Module 3",
                          options);
}

} // namespace osim::sync
