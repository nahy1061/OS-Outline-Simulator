#pragma once

#include <functional>
#include <string>
#include <vector>

namespace osim::ui {

enum class Color {
    Default,
    Cyan,
    Green,
    Yellow,
    Red,
    Blue,
    Bold
};

struct MenuOption {
    std::string label;
    std::string tag; // e.g., "SIM", "DEMO", "THEORY", "WSL" (optional)
    std::function<void()> action;
};

/// Initializes console settings (VT colors if supported, UTF-8 output).
void initConsole();

/// Returns true if stdout is an interactive terminal supporting ANSI sequences.
bool supportsAnsi();

/// Wraps text with ANSI color when supported; returns raw text otherwise.
std::string colorize(const std::string& text, Color color);

/// Clears the console when running interactively, or prints spacing otherwise.
void clearScreen();

/// Prints the main application header banner.
void printAppBanner();

/// Prints a section header with optional navigation breadcrumb.
void printSectionHeader(const std::string& title, const std::string& breadcrumb = "");

/// Prints a horizontal divider line.
void printDivider(char ch = '-', int width = 76);

/// Prints formatted status messages.
void printInfo(const std::string& message);
void printSuccess(const std::string& message);
void printWarning(const std::string& message);
void printError(const std::string& message);

/// Prints a reusable formatted ASCII table with automatic column widths.
void printTable(const std::vector<std::string>& headers,
                const std::vector<std::vector<std::string>>& rows,
                const std::vector<bool>& rightAlign = {});

/// Waits for the user to press Enter (no-op on EOF).
void pauseForEnter(const std::string& prompt = "Press Enter to continue...");

/// Runs a validated interactive menu loop until the user selects 0 (or EOF).
void runMenuLoop(const std::string& title,
                 const std::string& breadcrumb,
                 const std::vector<MenuOption>& options,
                 const std::string& exitLabel = "Back to Previous Menu");

} // namespace osim::ui
