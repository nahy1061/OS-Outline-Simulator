#include "Common/ConsoleUI.h"

#include <algorithm>
#include <iomanip>
#include <iostream>
#include <sstream>

#include "Common/AppInfo.h"
#include "Common/InputUtils.h"

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

namespace osim::ui {

namespace {
bool g_ansiEnabled = false;
bool g_interactive = false;
} // namespace

void initConsole() {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
    if (hOut != INVALID_HANDLE_VALUE) {
        DWORD mode = 0;
        if (GetConsoleMode(hOut, &mode)) {
            g_interactive = true;
            if (SetConsoleMode(hOut, mode | ENABLE_VIRTUAL_TERMINAL_PROCESSING)) {
                g_ansiEnabled = true;
            }
        }
    }
#else
    g_interactive = true;
    g_ansiEnabled = true;
#endif
}

bool supportsAnsi() {
    return g_ansiEnabled;
}

std::string colorize(const std::string& text, Color color) {
    if (!g_ansiEnabled || color == Color::Default) {
        return text;
    }

    const char* code = "";
    switch (color) {
        case Color::Cyan:   code = "\x1b[36m"; break;
        case Color::Green:  code = "\x1b[32m"; break;
        case Color::Yellow: code = "\x1b[33m"; break;
        case Color::Red:    code = "\x1b[31m"; break;
        case Color::Blue:   code = "\x1b[34m"; break;
        case Color::Bold:   code = "\x1b[1m";  break;
        default:            return text;
    }
    return std::string(code) + text + "\x1b[0m";
}

void clearScreen() {
    if (g_interactive && g_ansiEnabled) {
        std::cout << "\x1b[2J\x1b[H";
    } else {
        std::cout << "\n";
    }
}

void printDivider(char ch, int width) {
    std::cout << std::string(static_cast<std::size_t>(width), ch) << "\n";
}

void printAppBanner() {
    const int width = 76;
    std::cout << colorize("+" + std::string(width - 2, '=') + "+", Color::Cyan) << "\n";
    std::string line1 = std::string("  ") + APP_TITLE + "  |  " + COURSE_CODE;
    std::string line2 = std::string("  Version: ") + APP_VERSION + "  |  PMAS-AAUR UIIT Syllabus";
    if (static_cast<int>(line1.size()) < width - 2) {
        line1.append(width - 2 - line1.size(), ' ');
    }
    if (static_cast<int>(line2.size()) < width - 2) {
        line2.append(width - 2 - line2.size(), ' ');
    }
    std::cout << colorize("|", Color::Cyan) << colorize(line1, Color::Bold) << colorize("|", Color::Cyan) << "\n";
    std::cout << colorize("|", Color::Cyan) << line2 << colorize("|", Color::Cyan) << "\n";
    std::cout << colorize("+" + std::string(width - 2, '=') + "+", Color::Cyan) << "\n";
}

void printSectionHeader(const std::string& title, const std::string& breadcrumb) {
    printDivider('=', 76);
    if (!breadcrumb.empty()) {
        std::cout << colorize("Path: " + breadcrumb, Color::Blue) << "\n";
    }
    std::cout << colorize("  " + title, Color::Bold) << "\n";
    printDivider('=', 76);
}

void printInfo(const std::string& message) {
    std::cout << colorize("[INFO] ", Color::Cyan) << message << "\n";
}

void printSuccess(const std::string& message) {
    std::cout << colorize("[OK] ", Color::Green) << message << "\n";
}

void printWarning(const std::string& message) {
    std::cout << colorize("[WARN] ", Color::Yellow) << message << "\n";
}

void printError(const std::string& message) {
    std::cout << colorize("[ERR] ", Color::Red) << message << "\n";
}

void printTable(const std::vector<std::string>& headers,
                const std::vector<std::vector<std::string>>& rows,
                const std::vector<bool>& rightAlign) {
    if (headers.empty()) {
        return;
    }

    const std::size_t cols = headers.size();
    std::vector<std::size_t> widths(cols, 0);
    for (std::size_t c = 0; c < cols; ++c) {
        widths[c] = headers[c].size();
    }
    for (const auto& row : rows) {
        for (std::size_t c = 0; c < cols && c < row.size(); ++c) {
            widths[c] = std::max(widths[c], row[c].size());
        }
    }

    auto printBorder = [&]() {
        std::cout << "+";
        for (std::size_t c = 0; c < cols; ++c) {
            std::cout << std::string(widths[c] + 2, '-') << "+";
        }
        std::cout << "\n";
    };

    auto printRow = [&](const std::vector<std::string>& row, bool isHeader) {
        std::cout << "|";
        for (std::size_t c = 0; c < cols; ++c) {
            const std::string cell = (c < row.size()) ? row[c] : "";
            const bool alignRight = (!isHeader && c < rightAlign.size() && rightAlign[c]);
            std::ostringstream oss;
            oss << " " << (alignRight ? std::right : std::left)
                << std::setw(static_cast<int>(widths[c])) << cell << " ";
            std::cout << (isHeader ? colorize(oss.str(), Color::Bold) : oss.str()) << "|";
        }
        std::cout << "\n";
    };

    printBorder();
    printRow(headers, true);
    printBorder();
    for (const auto& row : rows) {
        printRow(row, false);
    }
    printBorder();
}

void pauseForEnter(const std::string& prompt) {
    if (!std::cin.good()) {
        return;
    }
    std::cout << "\n" << colorize(prompt, Color::Yellow);
    std::string dummy;
    std::getline(std::cin, dummy);
}

void runMenuLoop(const std::string& title,
                 const std::string& breadcrumb,
                 const std::vector<MenuOption>& options,
                 const std::string& exitLabel) {
    while (true) {
        clearScreen();
        printAppBanner();
        printSectionHeader(title, breadcrumb);

        for (std::size_t i = 0; i < options.size(); ++i) {
            std::ostringstream num;
            num << "  [" << (i + 1) << "] ";
            std::cout << colorize(num.str(), Color::Cyan);
            if (!options[i].tag.empty()) {
                std::cout << colorize("[" + options[i].tag + "] ", Color::Yellow);
            }
            std::cout << options[i].label << "\n";
        }
        std::cout << colorize("  [0] ", Color::Cyan) << exitLabel << "\n";
        printDivider('-', 76);

        int choice = 0;
        if (!input::readInt("Enter choice (0-" + std::to_string(options.size()) + "): ",
                            0, static_cast<int>(options.size()), choice)) {
            return; // EOF reached cleanly
        }

        if (choice == 0) {
            return;
        }

        const auto& selected = options[static_cast<std::size_t>(choice - 1)];
        if (selected.action) {
            selected.action();
        }
    }
}

} // namespace osim::ui
