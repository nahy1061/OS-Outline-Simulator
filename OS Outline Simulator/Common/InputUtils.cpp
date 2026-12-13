#include "Common/InputUtils.h"

#include <algorithm>
#include <cctype>
#include <iostream>
#include <sstream>

#include "Common/ConsoleUI.h"

namespace osim::input {

std::string trim(const std::string& text) {
    const auto first = std::find_if_not(text.begin(), text.end(),
                                        [](unsigned char ch) { return std::isspace(ch) != 0; });
    if (first == text.end()) {
        return "";
    }
    const auto last = std::find_if_not(text.rbegin(), text.rend(),
                                       [](unsigned char ch) { return std::isspace(ch) != 0; }).base();
    return std::string(first, last);
}

bool readLine(const std::string& prompt, std::string& outLine) {
    if (!std::cin.good()) {
        return false;
    }
    if (!prompt.empty()) {
        std::cout << prompt;
    }
    if (!std::getline(std::cin, outLine)) {
        return false;
    }
    return true;
}

namespace {

bool parseStrictInt(const std::string& token, int& outVal) {
    try {
        std::size_t pos = 0;
        const int val = std::stoi(token, &pos, 10);
        if (pos != token.size()) {
            return false;
        }
        outVal = val;
        return true;
    } catch (...) {
        return false;
    }
}

bool parseStrictDouble(const std::string& token, double& outVal) {
    try {
        std::size_t pos = 0;
        const double val = std::stod(token, &pos);
        if (pos != token.size()) {
            return false;
        }
        outVal = val;
        return true;
    } catch (...) {
        return false;
    }
}

} // namespace

bool readInt(const std::string& prompt, int minVal, int maxVal, int& outVal) {
    while (true) {
        std::string line;
        if (!readLine(prompt, line)) {
            return false;
        }
        const std::string cleaned = trim(line);
        int parsed = 0;
        if (cleaned.empty() || !parseStrictInt(cleaned, parsed)) {
            ui::printError("Invalid integer. Please enter a whole number.");
            continue;
        }
        if (parsed < minVal || parsed > maxVal) {
            ui::printError("Value out of range (" + std::to_string(minVal) + " to " +
                           std::to_string(maxVal) + ").");
            continue;
        }
        outVal = parsed;
        return true;
    }
}

bool readDouble(const std::string& prompt, double minVal, double maxVal, double& outVal) {
    while (true) {
        std::string line;
        if (!readLine(prompt, line)) {
            return false;
        }
        const std::string cleaned = trim(line);
        double parsed = 0.0;
        if (cleaned.empty() || !parseStrictDouble(cleaned, parsed)) {
            ui::printError("Invalid number. Please enter a valid numeric value.");
            continue;
        }
        if (parsed < minVal || parsed > maxVal) {
            std::ostringstream oss;
            oss << "Value out of range (" << minVal << " to " << maxVal << ").";
            ui::printError(oss.str());
            continue;
        }
        outVal = parsed;
        return true;
    }
}

bool readIntList(const std::string& prompt,
                 int minVal,
                 int maxVal,
                 std::size_t minCount,
                 std::size_t maxCount,
                 std::vector<int>& outValues) {
    while (true) {
        std::string line;
        if (!readLine(prompt, line)) {
            return false;
        }
        for (char& ch : line) {
            if (ch == ',') {
                ch = ' ';
            }
        }

        std::istringstream iss(line);
        std::vector<int> values;
        std::string token;
        bool valid = true;

        while (iss >> token) {
            int num = 0;
            if (!parseStrictInt(token, num)) {
                ui::printError("Invalid token '" + token + "'. Enter integers separated by spaces or commas.");
                valid = false;
                break;
            }
            if (num < minVal || num > maxVal) {
                ui::printError("Value " + std::to_string(num) + " out of range (" +
                               std::to_string(minVal) + " to " + std::to_string(maxVal) + ").");
                valid = false;
                break;
            }
            values.push_back(num);
        }

        if (!valid) {
            continue;
        }
        if (values.size() < minCount || values.size() > maxCount) {
            ui::printError("Expected between " + std::to_string(minCount) + " and " +
                           std::to_string(maxCount) + " values (got " +
                           std::to_string(values.size()) + ").");
            continue;
        }

        outValues = std::move(values);
        return true;
    }
}

bool readNonEmptyString(const std::string& prompt, std::string& outText) {
    while (true) {
        std::string line;
        if (!readLine(prompt, line)) {
            return false;
        }
        const std::string cleaned = trim(line);
        if (cleaned.empty()) {
            ui::printError("Input cannot be empty.");
            continue;
        }
        outText = cleaned;
        return true;
    }
}

bool readYesNo(const std::string& prompt, bool& outYes) {
    while (true) {
        std::string line;
        if (!readLine(prompt, line)) {
            return false;
        }
        std::string cleaned = trim(line);
        std::transform(cleaned.begin(), cleaned.end(), cleaned.begin(),
                       [](unsigned char ch) { return static_cast<char>(std::tolower(ch)); });
        if (cleaned == "y" || cleaned == "yes") {
            outYes = true;
            return true;
        }
        if (cleaned == "n" || cleaned == "no") {
            outYes = false;
            return true;
        }
        ui::printError("Please enter 'y' or 'n'.");
    }
}

} // namespace osim::input
