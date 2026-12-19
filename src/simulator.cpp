#include "gpuqueue/simulator.hpp"
#include <algorithm>
#include <queue>
#include <stdexcept>
#include <unordered_map>

namespace {
struct Event {
    int finish;
    int job;
    int gpu;
};
}

Schedule simulate(const std::vector<Job>& jobs,
                  const std::vector<Gpu>& gpus,
                  const CriticalPathResult& cp,
                  Policy policy) {
    const int n = static_cast<int>(jobs.size());
    const int g = static_cast<int>(gpus.size());
    SchedulingContext ctx{jobs, gpus, cp};

    // Honest early refusal: a job bigger than every oven can never run.
    int biggest = 0;
    for (const auto& gpu : gpus) biggest = std::max(biggest, gpu.memory_gb);
    for (const auto& job : jobs) {
        if (job.memory_gb > biggest)
            throw std::runtime_error("Job " + job.name + " needs " +
                std::to_string(job.memory_gb) + " GB but the biggest GPU has only " +
                std::to_string(biggest) + " GB");
    }

    // Same badge system as the strategist.
    std::unordered_map<int, int> index_of;
    for (int i = 0; i < n; ++i) index_of[jobs[i].id] = i;
    std::vector<int> waiting(n, 0);
    std::vector<std::vector<int>> followers(n);
    for (int i = 0; i < n; ++i) {
        for (int dep_id : jobs[i].depends_on) {
            followers[index_of.at(dep_id)].push_back(i);
            ++waiting[i];
        }
    }

    std::vector<int> ready;
    for (int i = 0; i < n; ++i)
        if (waiting[i] == 0) ready.push_back(i);

    std::vector<bool> gpu_busy(g, false);
    auto later = [](const Event& a, const Event& b) { return a.finish > b.finish; };
    std::priority_queue<Event, std::vector<Event>, decltype(later)> running(later);

    Schedule result;
    int time = 0;
    int finished = 0;

    while (finished < n) {
        // STEP 1: fill free ovens, one decision at a time
        bool assigned = true;
        while (assigned) {
            assigned = false;

            std::sort(ready.begin(), ready.end(), [&](int a, int b) {
                return more_urgent(policy, ctx, a, b);
            });

            std::vector<int> free_gpus;
            for (int gi = 0; gi < g; ++gi)
                if (!gpu_busy[gi]) free_gpus.push_back(gi);
            if (free_gpus.empty()) break;

            for (size_t r = 0; r < ready.size(); ++r) {
                int job = ready[r];
                int gpu = choose_gpu(policy, ctx, job, free_gpus);
                if (gpu < 0) continue;  // doesn't fit anywhere free; try the next job

                int end = time + runtime_on(jobs[job], gpus[gpu]);
                result.entries.push_back({job, gpu, time, end});
                running.push({end, job, gpu});
                gpu_busy[gpu] = true;
                ready.erase(ready.begin() + static_cast<long>(r));
                assigned = true;
                break;  // re-sort and re-check free ovens
            }
        }

        // STEP 2: jump the clock to the next finish
        if (running.empty())
            throw std::runtime_error("Scheduler stuck: ready jobs cannot be placed on any GPU");

        time = running.top().finish;
        while (!running.empty() && running.top().finish == time) {
            Event e = running.top();
            running.pop();
            gpu_busy[e.gpu] = false;
            ++finished;
            for (int next : followers[e.job])
                if (--waiting[next] == 0) ready.push_back(next);
        }
    }

    result.makespan_min = time;
    return result;
}