#include <iomanip>
#include <iostream>
#include <string>
#include "gpuqueue/analyzer.hpp"
#include "gpuqueue/exporter.hpp"
#include "gpuqueue/loader.hpp"
#include "gpuqueue/metrics.hpp"
#include "gpuqueue/simulator.hpp"

static void print_schedule(const std::string& title,
                           const std::vector<Job>& jobs,
                           const std::vector<Gpu>& gpus,
                           const Schedule& s) {
    std::cout << "\n--- " << title << " ---\n";
    for (const auto& e : s.entries) {
        std::cout << "  " << jobs[e.job_index].name << " on " << gpus[e.gpu_index].name
                  << "   " << e.start_min << " -> " << e.end_min << "\n";
    }
}

int main(int argc, char* argv[]) {
    std::string jobs_path = (argc > 1) ? argv[1] : "data/jobs_small.json";
    std::string gpus_path = (argc > 2) ? argv[2] : "data/gpus.json";
    bool verbose = (argc > 3 && std::string(argv[3]) == "--verbose");

    try {
        auto jobs = load_jobs(jobs_path);
        auto gpus = load_gpus(gpus_path);
        auto cp = analyze_critical_path(jobs);

        std::cout << "GPUQueue: " << jobs.size() << " jobs, " << gpus.size()
                  << " GPUs, critical path " << cp.length_min
                  << " min (on a speed-1.0 GPU)\n";

        Schedule fifo  = simulate(jobs, gpus, cp, Policy::Fifo);
        Schedule smart = simulate(jobs, gpus, cp, Policy::CriticalPath);
        Metrics mf = compute_metrics(jobs, gpus, fifo);
        Metrics ms = compute_metrics(jobs, gpus, smart);

        std::cout << std::fixed << std::setprecision(1);
        std::cout << "\n" << std::left << std::setw(26) << "SCOREBOARD"
                  << std::right << std::setw(10) << "FIFO" << std::setw(10) << "SMART" << "\n";
        std::cout << std::string(46, '-') << "\n";
        std::cout << std::left << std::setw(26) << "Makespan (min)"
                  << std::right << std::setw(10) << mf.makespan_min << std::setw(10) << ms.makespan_min << "\n";
        std::cout << std::left << std::setw(26) << "Late jobs"
                  << std::right << std::setw(10) << mf.late_jobs << std::setw(10) << ms.late_jobs << "\n";
        std::cout << std::left << std::setw(26) << "Total lateness (min)"
                  << std::right << std::setw(10) << mf.total_lateness_min << std::setw(10) << ms.total_lateness_min << "\n";
        std::cout << std::left << std::setw(26) << "GPU utilization (%)"
                  << std::right << std::setw(10) << mf.utilization_pct << std::setw(10) << ms.utilization_pct << "\n";
        for (size_t g = 0; g < gpus.size(); ++g) {
            std::cout << std::left << std::setw(26) << ("  " + gpus[g].name + " busy (%)")
                      << std::right << std::setw(10) << mf.gpu_utilization_pct[g]
                      << std::setw(10) << ms.gpu_utilization_pct[g] << "\n";
        }

        if (mf.makespan_min > 0) {
            double gain = 100.0 * (mf.makespan_min - ms.makespan_min) / mf.makespan_min;
            std::cout << "\nSmart scheduler finishes " << gain << "% faster than FIFO.\n";
        }

        write_schedule_json("output/schedule.json", jobs, gpus, cp, fifo, mf, smart, ms);
        std::cout << "Wrote output/schedule.json\n";

        if (verbose) {
            print_schedule("FIFO schedule", jobs, gpus, fifo);
            print_schedule("SMART schedule", jobs, gpus, smart);
        }
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << "\n";
        return 1;
    }
    return 0;
}