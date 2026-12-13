#include <iostream>

#include "Common/AppInfo.h"
#include "Modules/CpuScheduling/CpuSchedulingModule.h"
#include "Modules/Deadlocks/DeadlocksModule.h"
#include "Modules/FileDiskManagement/FileDiskModule.h"
#include "Modules/Fundamentals/FundamentalsModule.h"
#include "Modules/LinuxLabs/LinuxLabsModule.h"
#include "Modules/MemoryManagement/MemoryModule.h"
#include "Modules/Synchronization/SynchronizationModule.h"

int main() {
    std::cout << osim::APP_TITLE << " - " << osim::COURSE_CODE << "\n";
    std::cout << "Version: " << osim::APP_VERSION << "\n\n";
    std::cout << "Registered Modules (Phase 1 Setup Verification):\n";

    osim::fundamentals::runMenu();
    osim::cpu::runMenu();
    osim::sync::runMenu();
    osim::deadlock::runMenu();
    osim::memory::runMenu();
    osim::filedisk::runMenu();
    osim::linuxlabs::runMenu();

    return 0;
}
