#include "gpuqueue/exporter.hpp"
#include <cmath>
#include <filesystem>
#include <fstream>
#include <stdexcept>
#include <nlohmann/json.hpp>

using json = nlohmann::json;

static double round1(double x) { return std::round(x * 10.0) / 10.0; }

static json policy_to_json(const std::vector<Job>& jobs,
                           const std::vector<Gpu>& gpus,
                           const CriticalPathResult& cp,
                           const Schedule& schedule,
                           const Metrics& metrics) {
    json entries = json::array();
    for (const auto& e : schedule.entries) {
        const Job& job = jobs[e.job_index];
        int slack = cp.timing[e.job_index].slack;
        bool late = job.deadline_min >= 0 && e.end_min > job.deadline_min;
        entries.push_back({
            {"job_id", job.id},
            {"job", job.name},
            {"gpu", gpus[e.gpu_index].name},
            {"gpu_index", e.gpu_index},
            {"start_min", e.start_min},
            {"end_min", e.end_min},
            {"deadline_min", job.deadline_min},
            {"slack_min", slack},
            {"critical", slack == 0},
            {"late", late}
        });
    }

    json gpu_util = json::array();
    for (double pct : metrics.gpu_utilization_pct) gpu_util.push_back(round1(pct));

    json m = {
        {"makespan_min", metrics.makespan_min},
        {"late_jobs", metrics.late_jobs},
        {"total_lateness_min", metrics.total_lateness_min},
        {"worst_lateness_min", metrics.worst_lateness_min},
        {"utilization_pct", round1(metrics.utilization_pct)},
        {"gpu_utilization_pct", gpu_util}
    };

    return {{"metrics", m}, {"entries", entries}};
}

void write_schedule_json(const std::string& path,
                         const std::vector<Job>& jobs,
                         const std::vector<Gpu>& gpus,
                         const CriticalPathResult& cp,
                         const Schedule& fifo, const Metrics& fifo_metrics,
                         const Schedule& smart, const Metrics& smart_metrics) {
    json gpu_list = json::array();
    for (const auto& g : gpus) {
        gpu_list.push_back({{"id", g.id}, {"name", g.name},
                            {"memory_gb", g.memory_gb}, {"speed", g.speed}});
    }

    double gain = 0.0;
    if (fifo_metrics.makespan_min > 0)
        gain = 100.0 * (fifo_metrics.makespan_min - smart_metrics.makespan_min)
                     / fifo_metrics.makespan_min;

    json root = {
        {"critical_path_min", cp.length_min},
        {"improvement_pct", round1(gain)},
        {"gpus", gpu_list},
        {"fifo", policy_to_json(jobs, gpus, cp, fifo, fifo_metrics)},
        {"smart", policy_to_json(jobs, gpus, cp, smart, smart_metrics)}
    };

    std::filesystem::path p(path);
    if (p.has_parent_path()) std::filesystem::create_directories(p.parent_path());

    std::ofstream out(path);
    if (!out) throw std::runtime_error("Cannot write file: " + path);
    out << root.dump(2) << "\n";
}
