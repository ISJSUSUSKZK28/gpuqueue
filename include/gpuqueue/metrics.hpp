#pragma once
#include <vector>
#include "gpuqueue/simulator.hpp"
#include "gpuqueue/types.hpp"

struct Metrics {
    int makespan_min = 0;                    // when the last job finished
    int late_jobs = 0;                       // jobs that missed their deadline
    int total_lateness_min = 0;              // sum of minutes late over all late jobs
    int worst_lateness_min = 0;              // the single worst miss
    double utilization_pct = 0.0;            // how busy the whole cluster was
    std::vector<double> gpu_utilization_pct; // how busy each GPU was
};

Metrics compute_metrics(const std::vector<Job>& jobs,
                        const std::vector<Gpu>& gpus,
                        const Schedule& schedule);