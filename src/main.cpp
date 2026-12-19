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
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << "\n";
        return 1;
    }
    return 0;
}