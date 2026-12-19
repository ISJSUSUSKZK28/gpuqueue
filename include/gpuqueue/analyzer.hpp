#pragma once
#include <vector>
#include "gpuqueue/types.hpp"

// Returns job positions in a legal order (prerequisites first).
// Throws std::runtime_error if the dependencies form a cycle.
std::vector<int> topological_order(const std::vector<Job>& jobs);