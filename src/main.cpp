#include "gpuqueue/simulator.hpp"
#include "gpuqueue/analyzer.hpp"
#include <iostream>
#include <string>
#include "gpuqueue/loader.hpp"

int main(int argc, char* argv[]) {
    std::string jobs_path = (argc > 1) ? argv[1] : "data/jobs_small.json";
    std::string gpus_path = (argc > 2) ? argv[2] : "data/gpus.json";

    try {
        auto jobs = load_jobs(jobs_path);
        auto gpus = load_gpus(gpus_path);

        std::cout << "Loaded " << jobs.size() << " jobs and "
                  << gpus.size() << " GPUs\n";
        for (const auto& j : jobs) {
            std::cout << "  Job " << j.name << " (id " << j.id << "): "
                      << j.duration_min << " min, "
                      << j.depends_on.size() << " prerequisite(s)\n";
        }
        auto order = topological_order(jobs);
        std::cout << "Legal order:";
        for (int idx : order) std::cout << " " << jobs[idx].name;
        std::cout << "\n";
                auto cp = analyze_critical_path(jobs);
        std::cout << "Critical path length: " << cp.length_min << " min\n";
        for (size_t i = 0; i < jobs.size(); ++i) {
            const auto& t = cp.timing[i];
            std::cout << "  " << jobs[i].name
                      << "  start " << t.earliest_start
                      << "  finish " << t.earliest_finish
                      << "  slack " << t.slack
                      << (t.slack == 0 ? "  <-- CRITICAL" : "") << "\n";
        }
         for (Policy p : {Policy::Fifo, Policy::CriticalPath}) {
            Schedule s = simulate(jobs, gpus, cp, p);
            std::cout << "\n=== "
                      << (p == Policy::Fifo ? "FIFO baseline" : "Critical-path scheduler")
                      << " ===\n";
            for (const auto& e : s.entries) {
                std::cout << "  " << jobs[e.job_index].name
                          << " on " << gpus[e.gpu_index].name
                          << "   " << e.start_min << " -> " << e.end_min << "\n";
            }
            std::cout << "  Makespan: " << s.makespan_min << " min\n";
        }
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << "\n";
        return 1;
    }
    return 0;
}