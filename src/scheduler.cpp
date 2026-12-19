#include "gpuqueue/scheduler.hpp"
#include <algorithm>
#include <climits>
#include <cmath>

int runtime_on(const Job& job, const Gpu& gpu) {
    int minutes = static_cast<int>(std::ceil(job.duration_min / gpu.speed));
    return std::max(minutes, 1);
}

static int deadline_or_never(const Job& job) {
    return job.deadline_min < 0 ? INT_MAX : job.deadline_min;
}

bool more_urgent(Policy policy, const SchedulingContext& ctx, int a, int b) {
    if (policy == Policy::Fifo) return a < b;  // file order

    int slack_a = ctx.cp.timing[a].slack;
    int slack_b = ctx.cp.timing[b].slack;
    if (slack_a != slack_b) return slack_a < slack_b;       // least slack first

    int dl_a = deadline_or_never(ctx.jobs[a]);
    int dl_b = deadline_or_never(ctx.jobs[b]);
    if (dl_a != dl_b) return dl_a < dl_b;                   // earlier deadline first

    if (ctx.jobs[a].duration_min != ctx.jobs[b].duration_min)
        return ctx.jobs[a].duration_min > ctx.jobs[b].duration_min;  // longer first

    return a < b;  // final tie-break keeps results repeatable
}

int choose_gpu(Policy policy, const SchedulingContext& ctx, int job,
               const std::vector<int>& free_gpus) {
    int best = -1;
    for (int gi : free_gpus) {
        const Gpu& gpu = ctx.gpus[gi];
        if (gpu.memory_gb < ctx.jobs[job].memory_gb) continue;  // won't fit

        if (policy == Policy::Fifo) return gi;                  // first that fits

        if (best < 0) { best = gi; continue; }
        int rt_new  = runtime_on(ctx.jobs[job], gpu);
        int rt_best = runtime_on(ctx.jobs[job], ctx.gpus[best]);
        if (rt_new < rt_best ||
            (rt_new == rt_best && gpu.memory_gb < ctx.gpus[best].memory_gb))
            best = gi;
    }
    return best;
}