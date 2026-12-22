#include "gpuqueue/metrics.hpp"
#include <algorithm>

Metrics compute_metrics(const std::vector<Job>& jobs,
                        const std::vector<Gpu>& gpus,
                        const Schedule& schedule) {
    Metrics m;
    m.makespan_min = schedule.makespan_min;

    std::vector<long> busy(gpus.size(), 0);
    for (const auto& e : schedule.entries) {
        busy[e.gpu_index] += e.end_min - e.start_min;

        int deadline = jobs[e.job_index].deadline_min;
        if (deadline >= 0 && e.end_min > deadline) {
            int late_by = e.end_min - deadline;
            ++m.late_jobs;
            m.total_lateness_min += late_by;
            m.worst_lateness_min = std::max(m.worst_lateness_min, late_by);
        }
    }

    long total_busy = 0;
    for (size_t g = 0; g < gpus.size(); ++g) {
        total_busy += busy[g];
        double pct = m.makespan_min > 0 ? 100.0 * busy[g] / m.makespan_min : 0.0;
        m.gpu_utilization_pct.push_back(pct);
    }

    long capacity = static_cast<long>(m.makespan_min) * static_cast<long>(gpus.size());
    m.utilization_pct = capacity > 0 ? 100.0 * total_busy / capacity : 0.0;
    return m;
}