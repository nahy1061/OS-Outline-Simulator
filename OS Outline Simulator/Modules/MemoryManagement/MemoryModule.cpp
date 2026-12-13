#include "Modules/MemoryManagement/MemoryModule.h"

#include "Common/ConsoleUI.h"

namespace osim::memory {

namespace {
void showPendingPhase3() {
    osim::ui::printWarning("Memory Management simulations will be implemented in Phase 3 & 4.");
    osim::ui::pauseForEnter();
}
} // namespace

void runMenu() {
    const std::vector<osim::ui::MenuOption> options = {
        {"Contiguous Allocation: First/Best/Worst-Fit (Phase 3)", "SIM", showPendingPhase3},
        {"Paging & TLB Address Translation (Phase 3)", "SIM", showPendingPhase3},
        {"Page Replacement: FIFO, Optimal, LRU (Phase 3)", "SIM", showPendingPhase3},
        {"Segmentation & Thrashing Demo (Phase 4)", "DEMO", showPendingPhase3},
        {"Explore Theory & Diagrams (Phase 4)", "THEORY", showPendingPhase3}
    };
    osim::ui::runMenuLoop("Module 5: Memory Management & Virtual Memory",
                          "Main Menu > Module 5",
                          options);
}

} // namespace osim::memory
