#pragma once
#include <vector>
#include "gpuqueue/types.hpp"

// Returns job positions in a legal order (prerequisites first).
// Throws std::runtime_error if the dependencies form a cycle.
std::vector<int> topological_order(const std::vector<Job>& jobs);
struct JobTiming {
    int earliest_start = 0;
    int earliest_finish = 0;
    int latest_start = 0;
    int latest_finish = 0;
    int slack = 0;
};

struct CriticalPathResult {
    std::vector<JobTiming> timing;  // same positions as the jobs vector
    int length_min = 0;             // length of the critical path
};

CriticalPathResult analyze_critical_path(const std::vector<Job>& jobs);