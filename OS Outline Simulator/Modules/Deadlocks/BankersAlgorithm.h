#pragma once

#include <string>
#include <vector>

namespace osim::deadlock {

struct BankerState {
    int numProcesses = 0;
    int numResources = 0;
    std::vector<std::vector<int>> allocation;
    std::vector<std::vector<int>> maxNeed;
    std::vector<int> available;
};

struct SafetyStep {
    int processIndex = -1;
    std::vector<int> workBefore;
    std::vector<int> need;
    std::vector<int> workAfter;
};

struct SafetyResult {
    bool isSafe = false;
    std::vector<int> safeSequence;
    std::vector<SafetyStep> trace;
    std::string message;
};

struct ResourceRequestResult {
    bool validRequest = false;
    bool granted = false;
    std::string reason;
    SafetyResult safetyCheck;
};

/// Validates matrix dimensions, non-negative counts, and Allocation <= Max.
bool validateBankerState(const BankerState& state, std::string& outError);

/// Computes Need[i][j] = Max[i][j] - Allocation[i][j].
std::vector<std::vector<int>> computeNeed(const BankerState& state);

/// Runs Dijkstra's Banker's Safety Algorithm and returns the full step trace.
SafetyResult runSafetyAlgorithm(const BankerState& state);

/// Evaluates a resource request from processIdx; writes updated state to outNewState if granted.
ResourceRequestResult evaluateResourceRequest(const BankerState& state,
                                              int processIdx,
                                              const std::vector<int>& request,
                                              BankerState& outNewState);

} // namespace osim::deadlock
