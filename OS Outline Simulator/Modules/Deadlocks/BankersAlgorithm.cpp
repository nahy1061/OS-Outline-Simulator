#include "Modules/Deadlocks/BankersAlgorithm.h"

#include <sstream>

namespace osim::deadlock {

bool validateBankerState(const BankerState& state, std::string& outError) {
    if (state.numProcesses <= 0 || state.numResources <= 0) {
        outError = "Number of processes and resources must be positive.";
        return false;
    }
    const auto n = static_cast<std::size_t>(state.numProcesses);
    const auto m = static_cast<std::size_t>(state.numResources);

    if (state.allocation.size() != n || state.maxNeed.size() != n || state.available.size() != m) {
        outError = "Matrix or vector dimensions do not match process/resource counts.";
        return false;
    }

    for (std::size_t j = 0; j < m; ++j) {
        if (state.available[j] < 0) {
            outError = "Available resources cannot be negative.";
            return false;
        }
    }

    for (std::size_t i = 0; i < n; ++i) {
        if (state.allocation[i].size() != m || state.maxNeed[i].size() != m) {
            outError = "Row dimension mismatch in Allocation or Max matrix.";
            return false;
        }
        for (std::size_t j = 0; j < m; ++j) {
            if (state.allocation[i][j] < 0 || state.maxNeed[i][j] < 0) {
                outError = "Allocation and Max entries cannot be negative.";
                return false;
            }
            if (state.allocation[i][j] > state.maxNeed[i][j]) {
                outError = "Allocation exceeds Max for P" + std::to_string(i) +
                           " R" + std::to_string(j) + ".";
                return false;
            }
        }
    }

    return true;
}

std::vector<std::vector<int>> computeNeed(const BankerState& state) {
    const auto n = static_cast<std::size_t>(state.numProcesses);
    const auto m = static_cast<std::size_t>(state.numResources);
    std::vector<std::vector<int>> need(n, std::vector<int>(m, 0));
    for (std::size_t i = 0; i < n; ++i) {
        for (std::size_t j = 0; j < m; ++j) {
            need[i][j] = state.maxNeed[i][j] - state.allocation[i][j];
        }
    }
    return need;
}

SafetyResult runSafetyAlgorithm(const BankerState& state) {
    SafetyResult result;
    std::string err;
    if (!validateBankerState(state, err)) {
        result.isSafe = false;
        result.message = err;
        return result;
    }

    const auto n = static_cast<std::size_t>(state.numProcesses);
    const auto m = static_cast<std::size_t>(state.numResources);
    const auto need = computeNeed(state);

    std::vector<int> work = state.available;
    std::vector<bool> finish(n, false);

    while (result.safeSequence.size() < n) {
        bool progressed = false;
        for (std::size_t i = 0; i < n; ++i) {
            if (finish[i]) {
                continue;
            }
            bool canRun = true;
            for (std::size_t j = 0; j < m; ++j) {
                if (need[i][j] > work[j]) {
                    canRun = false;
                    break;
                }
            }
            if (canRun) {
                SafetyStep step;
                step.processIndex = static_cast<int>(i);
                step.workBefore = work;
                step.need = need[i];
                for (std::size_t j = 0; j < m; ++j) {
                    work[j] += state.allocation[i][j];
                }
                step.workAfter = work;
                finish[i] = true;
                result.trace.push_back(std::move(step));
                result.safeSequence.push_back(static_cast<int>(i));
                progressed = true;
            }
        }
        if (!progressed) {
            break;
        }
    }

    if (result.safeSequence.size() == n) {
        result.isSafe = true;
        std::ostringstream oss;
        oss << "System is in a SAFE state. Safe sequence: <";
        for (std::size_t i = 0; i < result.safeSequence.size(); ++i) {
            if (i > 0) {
                oss << ", ";
            }
            oss << "P" << result.safeSequence[i];
        }
        oss << ">";
        result.message = oss.str();
    } else {
        result.isSafe = false;
        result.message = "System is in an UNSAFE state (deadlock possible; no safe sequence exists).";
    }
    return result;
}

ResourceRequestResult evaluateResourceRequest(const BankerState& state,
                                              int processIdx,
                                              const std::vector<int>& request,
                                              BankerState& outNewState) {
    ResourceRequestResult res;
    std::string err;
    if (!validateBankerState(state, err)) {
        res.reason = err;
        return res;
    }
    if (processIdx < 0 || processIdx >= state.numProcesses) {
        res.reason = "Invalid process index.";
        return res;
    }
    if (static_cast<int>(request.size()) != state.numResources) {
        res.reason = "Request vector length does not match resource count.";
        return res;
    }

    const auto p = static_cast<std::size_t>(processIdx);
    const auto m = static_cast<std::size_t>(state.numResources);
    const auto need = computeNeed(state);

    for (std::size_t j = 0; j < m; ++j) {
        if (request[j] < 0) {
            res.reason = "Request values cannot be negative.";
            return res;
        }
        if (request[j] > need[p][j]) {
            res.reason = "Error: Process P" + std::to_string(processIdx) +
                         " has exceeded its maximum claim (Request > Need).";
            return res;
        }
    }

    res.validRequest = true;
    for (std::size_t j = 0; j < m; ++j) {
        if (request[j] > state.available[j]) {
            res.granted = false;
            res.reason = "Resources unavailable (Request > Available). P" +
                         std::to_string(processIdx) + " must wait.";
            return res;
        }
    }

    BankerState candidate = state;
    for (std::size_t j = 0; j < m; ++j) {
        candidate.available[j] -= request[j];
        candidate.allocation[p][j] += request[j];
    }

    res.safetyCheck = runSafetyAlgorithm(candidate);
    if (res.safetyCheck.isSafe) {
        res.granted = true;
        res.reason = "Request GRANTED. " + res.safetyCheck.message;
        outNewState = std::move(candidate);
    } else {
        res.granted = false;
        res.reason = "Request DENIED (would lead to an UNSAFE state; allocation rolled back).";
    }
    return res;
}

} // namespace osim::deadlock
