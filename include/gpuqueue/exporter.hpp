#pragma once
#include <string>
#include <vector>
#include "gpuqueue/analyzer.hpp"
#include "gpuqueue/metrics.hpp"
#include "gpuqueue/simulator.hpp"
#include "gpuqueue/types.hpp"

// Writes both schedules (FIFO and SMART) plus their scoreboards to one JSON file.
void write_schedule_json(const std::string& path,
                         const std::vector<Job>& jobs,
                         const std::vector<Gpu>& gpus,
                         const CriticalPathResult& cp,
                         const Schedule& fifo, const Metrics& fifo_metrics,
                         const Schedule& smart, const Metrics& smart_metrics);