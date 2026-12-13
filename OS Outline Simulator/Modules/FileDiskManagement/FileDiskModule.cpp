#include "Modules/FileDiskManagement/FileDiskModule.h"

#include "Common/ConsoleUI.h"

namespace osim::filedisk {

namespace {
void showPendingPhase4() {
    osim::ui::printWarning("File Systems & Disk Management simulations will be implemented in Phase 4.");
    osim::ui::pauseForEnter();
}
} // namespace

void runMenu() {
    const std::vector<osim::ui::MenuOption> options = {
        {"File Allocation Methods: Contiguous, Linked, Indexed (Phase 4)", "SIM", showPendingPhase4},
        {"Free Space Management Visualizer (Phase 4)", "SIM", showPendingPhase4},
        {"Disk I/O Scheduling: FCFS, SSTF, SCAN, C-SCAN (Phase 4)", "SIM", showPendingPhase4},
        {"Directory Structures & Inode/FAT Demo (Phase 4)", "DEMO", showPendingPhase4},
        {"Explore Theory & Diagrams (Phase 4)", "THEORY", showPendingPhase4}
    };
    osim::ui::runMenuLoop("Module 6: File Systems & Disk Management",
                          "Main Menu > Module 6",
                          options);
}

} // namespace osim::filedisk
