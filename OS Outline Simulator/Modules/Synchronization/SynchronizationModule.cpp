#include "Modules/Synchronization/SynchronizationModule.h"

#include <array>
#include <deque>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

#include "Common/ConsoleUI.h"
#include "Common/InputUtils.h"
#include "Common/TheoryViewer.h"

namespace osim::sync {

namespace {

std::string petersonStageName(int stage) {
    switch (stage) {
        case 0: return "Remainder Section";
        case 1: return "flag[i] = true";
        case 2: return "turn = j";
        case 3: return "while (flag[j] && turn == j)";
        case 4: return "CRITICAL SECTION";
        case 5: return "flag[i] = false (Exit)";
        default: return "Unknown";
    }
}

void runPetersonDemo() {
    bool flag[2] = {false, false};
    int turn = 0;
    int stage[2] = {0, 0};

    auto stepProcess = [&](int i) -> std::string {
        const int j = 1 - i;
        switch (stage[i]) {
            case 0:
                stage[i] = 1;
                return "P" + std::to_string(i) + " wants to enter C.S. -> ready for flag[" + std::to_string(i) + "]=true.";
            case 1:
                flag[i] = true;
                stage[i] = 2;
                return "P" + std::to_string(i) + " sets flag[" + std::to_string(i) + "] = true.";
            case 2:
                turn = j;
                stage[i] = 3;
                return "P" + std::to_string(i) + " politely sets turn = " + std::to_string(j) + ".";
            case 3:
                if (flag[j] && turn == j) {
                    return "P" + std::to_string(i) + " BLOCKED/SPINNING (flag[" + std::to_string(j) +
                           "]==true && turn==" + std::to_string(j) + ").";
                }
                stage[i] = 4;
                return "P" + std::to_string(i) + " ENTERS Critical Section!";
            case 4:
                stage[i] = 5;
                return "P" + std::to_string(i) + " finishes Critical Section -> exiting.";
            case 5:
                flag[i] = false;
                stage[i] = 0;
                return "P" + std::to_string(i) + " sets flag[" + std::to_string(i) + "] = false (back to Remainder).";
            default:
                return "";
        }
    };

    std::string lastLog = "Initialized: flag[0]=false, flag[1]=false, turn=0.";
    while (true) {
        ui::clearScreen();
        ui::printSectionHeader("Peterson's Algorithm (2-Process C.S. Solution)",
                               "Main Menu > Module 3 > Peterson's Algorithm");

        ui::printTable(
            {"Process", "Current Stage", "flag[i]", "In Critical Section?"},
            {
                {"P0", petersonStageName(stage[0]), flag[0] ? "true" : "false", stage[0] == 4 ? "YES" : "No"},
                {"P1", petersonStageName(stage[1]), flag[1] ? "true" : "false", stage[1] == 4 ? "YES" : "No"}
            });

        std::cout << "  Shared variable turn = " << turn << "\n";
        std::cout << "  Mutual Exclusion Check: "
                  << ((stage[0] == 4 && stage[1] == 4)
                          ? ui::colorize("VIOLATED", ui::Color::Red)
                          : ui::colorize("PRESERVED (at most 1 in C.S.)", ui::Color::Green))
                  << "\n";
        std::cout << "  Last Step: " << ui::colorize(lastLog, ui::Color::Cyan) << "\n";
        ui::printDivider('-', 76);

        std::cout << "  [1] Step P0   [2] Step P1   [3] Run Contention Scenario   [4] Reset   [0] Back\n";
        int choice = 0;
        if (!input::readInt("Choice (0-4): ", 0, 4, choice) || choice == 0) {
            return;
        }
        if (choice == 1) {
            lastLog = stepProcess(0);
        } else if (choice == 2) {
            lastLog = stepProcess(1);
        } else if (choice == 3) {
            flag[0] = flag[1] = false;
            turn = 0;
            stage[0] = stage[1] = 0;
            std::ostringstream oss;
            oss << "Interleaved race trace:\n";
            const int seq[] = {0, 0, 1, 1, 0, 1, 0, 1, 0, 1};
            for (int p : seq) {
                oss << "    -> " << stepProcess(p) << "\n";
            }
            lastLog = oss.str();
        } else {
            flag[0] = flag[1] = false;
            turn = 0;
            stage[0] = stage[1] = 0;
            lastLog = "State reset.";
        }
    }
}

void runBoundedBufferDemo() {
    int capacity = 4;
    ui::clearScreen();
    ui::printSectionHeader("Bounded-Buffer (Producer-Consumer) Semaphore Simulator",
                           "Main Menu > Module 3 > Bounded Buffer");
    if (!input::readInt("Enter buffer capacity (2-8, recommended 4): ", 2, 8, capacity)) {
        return;
    }

    std::vector<std::string> buffer(static_cast<std::size_t>(capacity), "-");
    int inIdx = 0;
    int outIdx = 0;
    int mutex = 1;
    int empty = capacity;
    int full = 0;
    int nextItem = 1;
    std::string lastLog = "Initialized semaphores: mutex=1, empty=" + std::to_string(capacity) + ", full=0.";

    auto produceOne = [&]() {
        if (empty == 0) {
            lastLog = "Producer BLOCKED at wait(empty): empty==0 (Buffer FULL!).";
            return;
        }
        --empty; // wait(empty)
        --mutex; // wait(mutex)
        const std::string item = "Item#" + std::to_string(nextItem++);
        buffer[static_cast<std::size_t>(inIdx)] = item;
        const int wroteAt = inIdx;
        inIdx = (inIdx + 1) % capacity;
        ++mutex; // signal(mutex)
        ++full;  // signal(full)
        lastLog = "Producer: wait(empty), wait(mutex) -> placed " + item + " at slot " +
                  std::to_string(wroteAt) + " -> signal(mutex), signal(full).";
    };

    auto consumeOne = [&]() {
        if (full == 0) {
            lastLog = "Consumer BLOCKED at wait(full): full==0 (Buffer EMPTY!).";
            return;
        }
        --full;  // wait(full)
        --mutex; // wait(mutex)
        const std::string item = buffer[static_cast<std::size_t>(outIdx)];
        buffer[static_cast<std::size_t>(outIdx)] = "-";
        const int readAt = outIdx;
        outIdx = (outIdx + 1) % capacity;
        ++mutex; // signal(mutex)
        ++empty; // signal(empty)
        lastLog = "Consumer: wait(full), wait(mutex) -> removed " + item + " from slot " +
                  std::to_string(readAt) + " -> signal(mutex), signal(empty).";
    };

    while (true) {
        ui::clearScreen();
        ui::printSectionHeader("Bounded-Buffer (Producer-Consumer) Semaphore Simulator",
                               "Main Menu > Module 3 > Bounded Buffer");

        std::cout << "  Semaphores -> mutex = " << mutex
                  << " | empty = " << empty
                  << " | full = " << full << "\n\n";
        std::cout << "  Circular Buffer (in=" << inIdx << ", out=" << outIdx << "):\n  ";
        for (int i = 0; i < capacity; ++i) {
            std::cout << "[" << i << ":" << buffer[static_cast<std::size_t>(i)] << "] ";
        }
        std::cout << "\n\n  Last Event: " << ui::colorize(lastLog, ui::Color::Cyan) << "\n";
        ui::printDivider('-', 76);

        std::cout << "  [1] Producer: produce()   [2] Consumer: consume()   [3] Fill & Drain Trace   [0] Back\n";
        int choice = 0;
        if (!input::readInt("Choice (0-3): ", 0, 3, choice) || choice == 0) {
            return;
        }
        if (choice == 1) {
            produceOne();
        } else if (choice == 2) {
            consumeOne();
        } else {
            std::ostringstream oss;
            for (int k = 0; k < capacity + 1; ++k) {
                produceOne();
                oss << "  " << lastLog << "\n";
            }
            for (int k = 0; k < 2; ++k) {
                consumeOne();
                oss << "  " << lastLog << "\n";
            }
            std::cout << "\n" << oss.str();
            ui::pauseForEnter();
        }
    }
}

void runDiningPhilosophersDemo() {
    enum class PhilState { Thinking, HungryLeftHeld, Eating };
    std::array<PhilState, 5> state = {
        PhilState::Thinking, PhilState::Thinking, PhilState::Thinking,
        PhilState::Thinking, PhilState::Thinking
    };
    std::array<int, 5> chopstickOwner = {-1, -1, -1, -1, -1}; // -1 free, else 0..4
    bool asymmetricMode = false;
    std::string lastLog = "Mode: Naive (All pick Left then Right -> susceptible to deadlock).";

    auto stateLabel = [](PhilState s) -> std::string {
        switch (s) {
            case PhilState::Thinking:       return "THINKING";
            case PhilState::HungryLeftHeld: return "HUNGRY (holds 1 stick)";
            case PhilState::Eating:         return "EATING (holds 2 sticks)";
        }
        return "";
    };

    auto resetAll = [&]() {
        state.fill(PhilState::Thinking);
        chopstickOwner.fill(-1);
    };

    auto stepPhil = [&](int p) {
        const int left = p;
        const int right = (p + 1) % 5;
        const int firstStick = (asymmetricMode && (p % 2 == 0)) ? right : left;
        const int secondStick = (firstStick == left) ? right : left;

        if (state[static_cast<std::size_t>(p)] == PhilState::Thinking) {
            if (chopstickOwner[static_cast<std::size_t>(firstStick)] == -1) {
                chopstickOwner[static_cast<std::size_t>(firstStick)] = p;
                state[static_cast<std::size_t>(p)] = PhilState::HungryLeftHeld;
                lastLog = "P" + std::to_string(p) + " picked up chopstick C" + std::to_string(firstStick) + ".";
            } else {
                lastLog = "P" + std::to_string(p) + " wants C" + std::to_string(firstStick) +
                          " (held by P" + std::to_string(chopstickOwner[static_cast<std::size_t>(firstStick)]) +
                          ") -> WAITING.";
            }
        } else if (state[static_cast<std::size_t>(p)] == PhilState::HungryLeftHeld) {
            if (chopstickOwner[static_cast<std::size_t>(secondStick)] == -1) {
                chopstickOwner[static_cast<std::size_t>(secondStick)] = p;
                state[static_cast<std::size_t>(p)] = PhilState::Eating;
                lastLog = "P" + std::to_string(p) + " picked up C" + std::to_string(secondStick) + " -> EATING!";
            } else {
                lastLog = "P" + std::to_string(p) + " blocked waiting for C" + std::to_string(secondStick) +
                          " (held by P" + std::to_string(chopstickOwner[static_cast<std::size_t>(secondStick)]) + ").";
            }
        } else {
            chopstickOwner[static_cast<std::size_t>(left)] = -1;
            chopstickOwner[static_cast<std::size_t>(right)] = -1;
            state[static_cast<std::size_t>(p)] = PhilState::Thinking;
            lastLog = "P" + std::to_string(p) + " finished eating and released C" +
                      std::to_string(left) + " & C" + std::to_string(right) + ".";
        }
    };

    while (true) {
        ui::clearScreen();
        ui::printSectionHeader("Dining Philosophers Simulator",
                               "Main Menu > Module 3 > Dining Philosophers");

        std::cout << "  Strategy: "
                  << (asymmetricMode
                          ? ui::colorize("Asymmetric Ordering (Deadlock-Free)", ui::Color::Green)
                          : ui::colorize("Naive Left-then-Right (Deadlock-Prone)", ui::Color::Yellow))
                  << "\n\n";

        std::vector<std::vector<std::string>> rows;
        int hungryCount = 0;
        for (int i = 0; i < 5; ++i) {
            if (state[static_cast<std::size_t>(i)] == PhilState::HungryLeftHeld) {
                ++hungryCount;
            }
            const int l = i;
            const int r = (i + 1) % 5;
            rows.push_back({
                "P" + std::to_string(i),
                stateLabel(state[static_cast<std::size_t>(i)]),
                "C" + std::to_string(l) + (chopstickOwner[static_cast<std::size_t>(l)] == i ? " (Held)" : " (Free)"),
                "C" + std::to_string(r) + (chopstickOwner[static_cast<std::size_t>(r)] == i ? " (Held)" : " (Free)")
            });
        }
        ui::printTable({"Philosopher", "State", "Left Stick", "Right Stick"}, rows);

        if (hungryCount == 5) {
            ui::printError("DEADLOCK DETECTED: All 5 philosophers hold 1 chopstick and wait in a cycle!");
        }
        std::cout << "  Last Event: " << ui::colorize(lastLog, ui::Color::Cyan) << "\n";
        ui::printDivider('-', 76);

        std::cout << "  [1] Step a Philosopher (P0-P4)\n";
        std::cout << "  [2] Simulate All 5 Grabbing First Chopstick\n";
        std::cout << "  [3] Toggle Strategy (Naive <-> Asymmetric)\n";
        std::cout << "  [4] Reset Table\n";
        std::cout << "  [0] Back\n";

        int choice = 0;
        if (!input::readInt("Choice (0-4): ", 0, 4, choice) || choice == 0) {
            return;
        }
        if (choice == 1) {
            int p = 0;
            if (input::readInt("Philosopher index (0-4): ", 0, 4, p)) {
                stepPhil(p);
            }
        } else if (choice == 2) {
            resetAll();
            for (int p = 0; p < 5; ++p) {
                stepPhil(p);
            }
            if (!asymmetricMode) {
                lastLog = "All P0..P4 grabbed their left chopsticks simultaneously -> Circular Wait Deadlock!";
            } else {
                for (int p = 0; p < 5; ++p) {
                    stepPhil(p);
                }
                lastLog = "Asymmetric ordering allowed a philosopher to acquire both chopsticks without deadlock!";
            }
        } else if (choice == 3) {
            asymmetricMode = !asymmetricMode;
            resetAll();
            lastLog = asymmetricMode
                          ? "Switched to Asymmetric Ordering (even picks right first, odd picks left first)."
                          : "Switched to Naive Left-then-Right strategy.";
        } else {
            resetAll();
            lastLog = "Table reset.";
        }
    }
}

void runSyncTheory() {
    const std::vector<theory::TheoryTopic> topics = {
        {
            "Critical Section Problem & Three Requirements",
            "Theory Week 7 | Ch. 6",
            "When concurrent processes access shared data, race conditions can corrupt state. "
            "A Critical Section (C.S.) is the code segment accessing shared resources that must execute atomically.",
            {
                "1. Mutual Exclusion: At most one process can be executing in its C.S. at a time.",
                "2. Progress: If no process is in its C.S. and some wish to enter, selection cannot be postponed indefinitely.",
                "3. Bounded Waiting: A bound must exist on how many times other processes enter C.S. after a process requests entry."
            },
            "Two processes executing counter++ concurrently without synchronization can lose updates when load/add/store instructions interleave.",
            "  do { [Entry Section] -> [CRITICAL SECTION] -> [Exit Section] -> [Remainder] } while(true);"
        },
        {
            "Peterson's Solution & Hardware Synchronization",
            "Theory Week 8 | Ch. 6",
            "Peterson's Algorithm is a classic software solution for 2 processes using shared flag[2] and turn. "
            "Modern CPUs provide atomic hardware primitives like TestAndSet() and CompareAndSwap() (Swap).",
            {
                "Peterson's satisfies Mutual Exclusion, Progress, and Bounded Waiting (assuming sequential memory ordering).",
                "TestAndSet(&lock): Atomically returns old value of lock and sets lock = true.",
                "Hardware spinlocks are fast for short kernel locks on multicore CPUs, but waste CPU cycles via busy-waiting on single cores."
            },
            "while (TestAndSet(&lock)); /* spin */  ... critical section ...  lock = false;",
            "  Peterson Entry: flag[i]=true; turn=j; while(flag[j] && turn==j);"
        },
        {
            "Semaphores, Monitors & Classical Problems",
            "Theory Week 8 | Ch. 6",
            "A Semaphore S is an integer synchronization tool accessed via atomic wait(S) and signal(S). "
            "A Monitor is a high-level language construct encapsulating shared data, procedures, and condition variables.",
            {
                "Binary Semaphore (0 or 1) acts like a mutex; Counting Semaphore tracks multiple identical resources.",
                "Condition Variables inside Monitors support wait() and signal() (Hoare vs Mesa semantics).",
                "Classical Problems: Bounded-Buffer (Producer-Consumer), Readers-Writers, Dining Philosophers."
            },
            "In Bounded-Buffer, empty=N, full=0, mutex=1 prevent buffer overflow/underflow and data races.",
            "  Monitor Box { shared data; cond x; entry proc f() { ... x.wait(); ... x.signal(); } }"
        }
    };
    theory::runTheoryBrowser("Module 3: Process Synchronization",
                             "Main Menu > Module 3 > Theory",
                             topics);
}

} // namespace

void runMenu() {
    const std::vector<ui::MenuOption> options = {
        {"Peterson's Algorithm Step-by-Step Demo", "DEMO", runPetersonDemo},
        {"Bounded-Buffer (Producer-Consumer) Simulator", "DEMO", runBoundedBufferDemo},
        {"Dining Philosophers Simulator", "DEMO", runDiningPhilosophersDemo},
        {"Explore Theory & Diagrams (Weeks 7-8)", "THEORY", runSyncTheory}
    };
    osim::ui::runMenuLoop("Module 3: Process Synchronization",
                          "Main Menu > Module 3",
                          options);
}

} // namespace osim::sync
