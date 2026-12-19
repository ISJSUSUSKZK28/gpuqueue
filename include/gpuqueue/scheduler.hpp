#pragma once
#include <vector>
#include "gpuqueue/analyzer.hpp"
#include "gpuqueue/types.hpp"

enum class Policy { Fifo, CriticalPath };

// Everything the chef is allowed to look at.
struct SchedulingContext {
    const std::vector<Job>& jobs;
    const std::vector<Gpu>& gpus;
    const CriticalPathResult& cp;
};

// How many minutes this job really takes on this particular GPU.
int runtime_on(const Job& job, const Gpu& gpu);

// Decision 1: should job a go before job b?
bool more_urgent(Policy policy, const SchedulingContext& ctx, int a, int b);

// Decision 2: which free GPU gets this job? Returns -1 if none can take it.
int choose_gpu(Policy policy, const SchedulingContext& ctx, int job,
               const std::vector<int>& free_gpus);