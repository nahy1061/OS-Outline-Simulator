#include "Modules/LinuxLabs/LinuxLabsModule.h"

#include "Common/ConsoleUI.h"

namespace osim::linuxlabs {

namespace {
void showPendingPhase5() {
    osim::ui::printWarning("WSL 2 Ubuntu Linux lab programs will be implemented in Phase 5.");
    osim::ui::pauseForEnter();
}
} // namespace

void runMenu() {
    const std::vector<osim::ui::MenuOption> options = {
        {"Compile & Run WSL 2 Ubuntu Lab Programs (Phase 5)", "WSL", showPendingPhase5}
    };
    osim::ui::runMenuLoop("Linux System Call Labs (WSL 2 Ubuntu)",
                          "Main Menu > Linux Labs",
                          options);
}

} // namespace osim::linuxlabs
