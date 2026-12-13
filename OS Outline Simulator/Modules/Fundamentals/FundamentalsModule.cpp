#include "Modules/Fundamentals/FundamentalsModule.h"

#include <algorithm>
#include <deque>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

#include "Common/ConsoleUI.h"
#include "Common/InputUtils.h"
#include "Common/TheoryViewer.h"

namespace osim::fundamentals {

namespace {

enum class ProcState {
    New,
    Ready,
    Running,
    Waiting,
    Terminated
};

std::string stateToString(ProcState s) {
    switch (s) {
        case ProcState::New:        return "NEW";
        case ProcState::Ready:      return "READY";
        case ProcState::Running:    return "RUNNING";
        case ProcState::Waiting:    return "WAITING";
        case ProcState::Terminated: return "TERMINATED";
    }
    return "UNKNOWN";
}

struct SimulatedPCB {
    int pid = 100;
    std::string name;
    ProcState state = ProcState::New;
    int programCounter = 0;
    int cpuTimeUsed = 0;
    int priority = 1;
    std::string lastEvent = "Created";
};

void renderProcessStateDiagram(const std::vector<SimulatedPCB>& pcbs) {
    std::cout << "\n" << ui::colorize("[5-State Process Lifecycle Diagram]", ui::Color::Yellow) << "\n";
    std::cout << "  [NEW] --admit--> [READY] <--dispatch/preempt--> [RUNNING] --exit--> [TERMINATED]\n";
    std::cout << "                      ^                              |\n";
    std::cout << "                      +------- I/O complete ---- [WAITING] <--I/O wait--+\n\n";

    std::vector<std::vector<std::string>> rows;
    for (const auto& p : pcbs) {
        rows.push_back({
            std::to_string(p.pid),
            p.name,
            stateToString(p.state),
            "0x" + std::to_string(1000 + p.programCounter * 4),
            std::to_string(p.cpuTimeUsed),
            std::to_string(p.priority),
            p.lastEvent
        });
    }
    if (rows.empty()) {
        ui::printInfo("No active PCBs. Create a process to begin.");
    } else {
        ui::printTable({"PID", "Name", "State", "PC", "CPU Time", "Prio", "Last Transition"},
                       rows, {true, false, false, false, true, true, false});
    }
}

void runProcessLifecycleDemo() {
    std::vector<SimulatedPCB> pcbs = {
        {101, "init_shell", ProcState::Running, 3, 3, 2, "Dispatched to CPU"},
        {102, "file_loader", ProcState::Ready, 0, 0, 1, "Admitted to Ready Queue"},
        {103, "disk_logger", ProcState::Waiting, 5, 2, 3, "Waiting for Disk I/O"}
    };
    int nextPid = 104;

    while (true) {
        ui::clearScreen();
        ui::printSectionHeader("Process State & PCB Lifecycle Demo",
                               "Main Menu > Module 1 > PCB Lifecycle");
        renderProcessStateDiagram(pcbs);

        std::cout << "\nActions:\n";
        std::cout << "  [1] Create New Process (NEW)        [5] Dispatch READY -> RUNNING\n";
        std::cout << "  [2] Admit NEW -> READY              [6] Preempt RUNNING -> READY\n";
        std::cout << "  [3] Request I/O (RUNNING -> WAITING)[7] Terminate RUNNING -> TERMINATED\n";
        std::cout << "  [4] Complete I/O (WAITING -> READY) [0] Back\n";

        int action = 0;
        if (!input::readInt("Select action (0-7): ", 0, 7, action) || action == 0) {
            return;
        }

        if (action == 1) {
            std::string name;
            if (!input::readNonEmptyString("Enter process name (e.g. worker): ", name)) {
                return;
            }
            int prio = 1;
            if (!input::readInt("Priority (1-10): ", 1, 10, prio)) {
                return;
            }
            pcbs.push_back({nextPid++, name, ProcState::New, 0, 0, prio, "Created (NEW)"});
            ui::printSuccess("Created PCB for " + name + ".");
            ui::pauseForEnter();
            continue;
        }

        int targetPid = 0;
        if (!input::readInt("Enter target PID: ", 100, 9999, targetPid)) {
            return;
        }
        auto it = std::find_if(pcbs.begin(), pcbs.end(),
                               [targetPid](const SimulatedPCB& p) { return p.pid == targetPid; });
        if (it == pcbs.end()) {
            ui::printError("PID " + std::to_string(targetPid) + " not found.");
            ui::pauseForEnter();
            continue;
        }

        switch (action) {
            case 2:
                if (it->state == ProcState::New) {
                    it->state = ProcState::Ready;
                    it->lastEvent = "Long-term scheduler admitted";
                    ui::printSuccess("PID " + std::to_string(it->pid) + " -> READY.");
                } else {
                    ui::printError("Process must be in NEW state.");
                }
                break;
            case 3:
                if (it->state == ProcState::Running) {
                    it->state = ProcState::Waiting;
                    it->lastEvent = "Blocked on I/O event";
                    ui::printSuccess("PID " + std::to_string(it->pid) + " -> WAITING.");
                } else {
                    ui::printError("Only a RUNNING process can block for I/O.");
                }
                break;
            case 4:
                if (it->state == ProcState::Waiting) {
                    it->state = ProcState::Ready;
                    it->lastEvent = "I/O interrupt completed";
                    ui::printSuccess("PID " + std::to_string(it->pid) + " -> READY.");
                } else {
                    ui::printError("Process must be in WAITING state.");
                }
                break;
            case 5: {
                if (it->state != ProcState::Ready) {
                    ui::printError("Process must be in READY state to dispatch.");
                    break;
                }
                for (auto& other : pcbs) {
                    if (other.state == ProcState::Running) {
                        other.state = ProcState::Ready;
                        other.lastEvent = "Context-switched out";
                    }
                }
                it->state = ProcState::Running;
                it->programCounter += 2;
                it->cpuTimeUsed += 2;
                it->lastEvent = "Short-term scheduler dispatched";
                ui::printSuccess("PID " + std::to_string(it->pid) + " -> RUNNING (PC & CPU time updated).");
                break;
            }
            case 6:
                if (it->state == ProcState::Running) {
                    it->state = ProcState::Ready;
                    it->programCounter += 1;
                    it->cpuTimeUsed += 1;
                    it->lastEvent = "Timer interrupt preemption";
                    ui::printSuccess("PID " + std::to_string(it->pid) + " -> READY.");
                } else {
                    ui::printError("Only a RUNNING process can be preempted.");
                }
                break;
            case 7:
                if (it->state == ProcState::Running) {
                    it->state = ProcState::Terminated;
                    it->lastEvent = "exit() syscall completed";
                    ui::printSuccess("PID " + std::to_string(it->pid) + " -> TERMINATED.");
                } else {
                    ui::printError("Only a RUNNING process can exit cleanly.");
                }
                break;
            default:
                break;
        }
        ui::pauseForEnter();
    }
}

void runIpcDemo() {
    std::deque<std::string> messageQueue;
    constexpr std::size_t kQueueCap = 4;
    std::string sharedMemoryRegion = "<empty>";
    int sharedVersion = 0;

    while (true) {
        ui::clearScreen();
        ui::printSectionHeader("IPC Demo: Message Passing vs Shared Memory",
                               "Main Menu > Module 1 > IPC Demo");

        std::cout << ui::colorize("[1] Message Passing (Kernel-Mediated Queue, Cap=4)", ui::Color::Yellow) << "\n";
        if (messageQueue.empty()) {
            std::cout << "  Queue: [empty]\n";
        } else {
            std::cout << "  Queue (front -> back): ";
            for (const auto& msg : messageQueue) {
                std::cout << "[\"" << msg << "\"] ";
            }
            std::cout << "\n";
        }

        std::cout << "\n" << ui::colorize("[2] Shared Memory Region (Direct Memory Segment)", ui::Color::Yellow) << "\n";
        std::cout << "  Segment Content : \"" << sharedMemoryRegion << "\" (Write Seq #" << sharedVersion << ")\n";
        std::cout << "  Note: Shared memory avoids kernel copy per access, but requires synchronization.\n";

        ui::printDivider('-', 76);
        std::cout << "  [1] send(msg) to Message Queue\n";
        std::cout << "  [2] receive() from Message Queue\n";
        std::cout << "  [3] Producer writes to Shared Memory\n";
        std::cout << "  [4] Consumer reads Shared Memory\n";
        std::cout << "  [0] Back\n";

        int choice = 0;
        if (!input::readInt("Choice (0-4): ", 0, 4, choice) || choice == 0) {
            return;
        }

        if (choice == 1) {
            if (messageQueue.size() >= kQueueCap) {
                ui::printWarning("Message Queue FULL -> Sender would block (blocking send).");
            } else {
                std::string msg;
                if (input::readNonEmptyString("Enter message payload: ", msg)) {
                    messageQueue.push_back(msg);
                    ui::printSuccess("Kernel copied message into IPC queue.");
                }
            }
        } else if (choice == 2) {
            if (messageQueue.empty()) {
                ui::printWarning("Message Queue EMPTY -> Receiver would block (blocking receive).");
            } else {
                ui::printSuccess("Received message: \"" + messageQueue.front() + "\"");
                messageQueue.pop_front();
            }
        } else if (choice == 3) {
            std::string data;
            if (input::readNonEmptyString("Enter data to write into shared segment: ", data)) {
                sharedMemoryRegion = data;
                ++sharedVersion;
                ui::printSuccess("Producer wrote directly to mapped shared pages (Seq #" +
                                 std::to_string(sharedVersion) + ").");
            }
        } else if (choice == 4) {
            ui::printInfo("Consumer read shared segment: \"" + sharedMemoryRegion + "\"");
        }
        ui::pauseForEnter();
    }
}

void runFundamentalsTheory() {
    const std::vector<theory::TheoryTopic> topics = {
        {
            "OS Definition, Hardware Organization & Interrupts",
            "Theory Week 1-2 | Ch. 1",
            "An Operating System is system software that manages computer hardware, provides "
            "common services for application programs, and acts as a resource allocator and control program.",
            {
                "Device & Device Controller: Each I/O controller manages a specific device type and maintains local buffers/registers.",
                "Bootstrap Program: Stored in ROM/EEPROM firmware; initializes hardware and loads the OS kernel at boot.",
                "I/O Methods: Polling (busy-waiting), Interrupt-driven I/O (CPU notified via Interrupt Vector), and DMA (Direct Memory Access transfers blocks without per-byte CPU intervention)."
            },
            "When a disk read finishes, the disk controller asserts an interrupt line; the CPU saves its PC/registers, indexes the Interrupt Vector Table, runs the ISR, and resumes execution.",
            "  +-----+   request   +------------------+   DMA block   +--------+\n"
            "  | CPU | ----------> | DeviceController | ------------> |  RAM   |\n"
            "  +-----+ <--IRQ----- +------------------+               +--------+\n"
            "     |---> Interrupt Vector Table ---> Interrupt Service Routine (ISR)"
        },
        {
            "Dual-Mode Operation, Timer & Processor Systems",
            "Theory Week 2 | Ch. 1-2",
            "Hardware protection relies on Dual-Mode execution (User Mode bit=1, Kernel Mode bit=0) "
            "and a programmable Timer to prevent user programs from monopolizing the CPU or corrupting kernel memory.",
            {
                "Privileged instructions (I/O, halt, mode switch, timer set) execute only in Kernel Mode.",
                "System Calls trap from User Mode into Kernel Mode cleanly via software interrupts.",
                "Multiprocessor / Parallel Systems (Tightly Coupled): Share memory & clock; increase throughput, economy of scale, and reliability (SMP vs Asymmetric)."
            },
            "Before dispatching a user process, the OS sets the hardware timer. When the counter hits 0, a timer interrupt forces a trap back to Kernel Mode.",
            "  [User Mode (mode=1)] --system call / timer IRQ--> [Kernel Mode (mode=0)]\n"
            "  [User Mode (mode=1)] <--return from trap (IRET)-- [Executes privileged op]"
        },
        {
            "Processes, PCB & Process Schedulers",
            "Theory Week 3 | Ch. 3",
            "A process is a program in execution. Its runtime state is stored in a Process Control Block (PCB) "
            "containing PID, process state, program counter, CPU registers, scheduling info, memory pointers, and I/O status.",
            {
                "Long-term scheduler (Job): Controls degree of multiprogramming (New -> Ready).",
                "Short-term scheduler (CPU): Selects next ready process for CPU (Ready -> Running) very frequently.",
                "Medium-term scheduler (Swapper): Swaps processes out/in of memory to reduce contention."
            },
            "During a context switch, the kernel saves the outgoing process state into its PCB and reloads the incoming process's PCB.",
            "  [NEW] --> [READY] <====> [RUNNING] --> [TERMINATED]\n"
            "              ^                |\n"
            "              +-- [WAITING] <--+"
        },
        {
            "Interprocess Communication (IPC)",
            "Theory Week 4 | Ch. 3 (excl. 3.5)",
            "Cooperating processes exchange data using two fundamental IPC models: Message Passing and Shared Memory "
            "(plus Client-Server paradigms such as sockets and RPC).",
            {
                "Message Passing: Kernel-managed send()/receive() primitives; easy for small data and distributed nodes.",
                "Shared Memory: Processes map a common memory region; maximum speed after setup, requires explicit synchronization.",
                "Synchronization modes: Blocking (synchronous) vs Non-blocking (asynchronous) send/receive."
            },
            "In POSIX/SysV, shmget()+shmat() attach shared pages, whereas pipe() or msgget() pass messages through kernel buffers.",
            "  Message Passing: [Proc A] --send--> [Kernel Queue] --recv--> [Proc B]\n"
            "  Shared Memory  : [Proc A] --direct read/write--> [Shared RAM] <-- [Proc B]"
        },
        {
            "Thread Management & Multithreading Models",
            "Theory Week 4-5 | Ch. 4",
            "A thread is the basic unit of CPU utilization within a process, sharing code, data, and open files "
            "while maintaining its own thread ID, program counter, register set, and stack.",
            {
                "Benefits: Responsiveness, resource sharing, economy (cheaper creation/context switch), scalability on multicore CPUs.",
                "Many-to-One: Many user threads mapped to 1 kernel thread (blocks whole process on syscall).",
                "One-to-One: Each user thread maps to 1 kernel thread (Windows, Linux; true parallelism).",
                "Many-to-Many: Multiplexes M user threads onto N<=M kernel threads (older Solaris models).",
                "Threading Issues: fork()/exec() semantics, signal handling, thread cancellation, thread-local storage."
            },
            "In Linux, clone() creates threads with shared address spaces (1:1 model via pthreads); Java threads map onto host OS threads.",
            "  Many-to-One (M:1)     One-to-One (1:1)       Many-to-Many (M:N)\n"
            "    U1  U2  U3           U1   U2   U3            U1  U2  U3  U4\n"
            "     \\  |  /              |    |    |              \\ |   | /\n"
            "      [ K1 ]             K1   K2   K3              [K1] [K2]"
        }
    };
    theory::runTheoryBrowser("Module 1: OS Fundamentals & Process Management",
                             "Main Menu > Module 1 > Theory",
                             topics);
}

} // namespace

void runMenu() {
    const std::vector<ui::MenuOption> options = {
        {"Process State & PCB Lifecycle Demo", "DEMO", runProcessLifecycleDemo},
        {"IPC Simulation: Message Passing & Shared Memory", "DEMO", runIpcDemo},
        {"Explore Theory & Diagrams (Weeks 1-5)", "THEORY", runFundamentalsTheory}
    };
    osim::ui::runMenuLoop("Module 1: OS Fundamentals & Process Management",
                          "Main Menu > Module 1",
                          options);
}

} // namespace osim::fundamentals
