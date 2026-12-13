#pragma once

#include <cstddef>
#include <string>
#include <vector>

namespace osim::input {

/// Trims leading and trailing whitespace from a string.
std::string trim(const std::string& text);

/// Reads a full line from std::cin. Returns false on EOF/stream failure.
bool readLine(const std::string& prompt, std::string& outLine);

/// Reads and validates an integer in [minVal, maxVal]. Returns false on EOF.
bool readInt(const std::string& prompt, int minVal, int maxVal, int& outVal);

/// Reads and validates a floating-point value in [minVal, maxVal]. Returns false on EOF.
bool readDouble(const std::string& prompt, double minVal, double maxVal, double& outVal);

/// Reads a space- or comma-separated list of integers in [minVal, maxVal].
bool readIntList(const std::string& prompt,
                 int minVal,
                 int maxVal,
                 std::size_t minCount,
                 std::size_t maxCount,
                 std::vector<int>& outValues);

/// Reads a non-empty trimmed string. Returns false on EOF.
bool readNonEmptyString(const std::string& prompt, std::string& outText);

/// Reads y/yes/n/no confirmation. Returns false on EOF.
bool readYesNo(const std::string& prompt, bool& outYes);

} // namespace osim::input
