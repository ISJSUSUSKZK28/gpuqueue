#pragma once
#include <vector>
#include "gpuqueue/analyzer.hpp"
#include "gpuqueue/scheduler.hpp"
#include "gpuqueue/types.hpp"

struct ScheduledJob {
    int job_index;
    int gpu_index;
    int start_min;
    int end_min;
};

struct Schedule {
    std::vector<ScheduledJob> entries;
    int makespan_min = 0;   // when the last job finishes
};

Schedule simulate(const std::vector<Job>& jobs,
                  const std::vector<Gpu>& gpus,
                  const CriticalPathResult& cp,
                  Policy policy);