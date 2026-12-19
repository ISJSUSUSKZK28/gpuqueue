#include <algorithm>
#include "gpuqueue/analyzer.hpp"
#include <queue>
#include <stdexcept>
#include <unordered_map>

std::vector<int> topological_order(const std::vector<Job>& jobs) {
    const int n = static_cast<int>(jobs.size());

    // job id -> position in the vector
    std::unordered_map<int, int> index_of;
    for (int i = 0; i < n; ++i) index_of[jobs[i].id] = i;

    // waiting[i]   = the badge number: friends job i still waits for
    // followers[i] = who is waiting for job i
    std::vector<int> waiting(n, 0);
    std::vector<std::vector<int>> followers(n);
    for (int i = 0; i < n; ++i) {
        for (int dep_id : jobs[i].depends_on) {
            int dep = index_of.at(dep_id);
            followers[dep].push_back(i);
            ++waiting[i];
        }
    }

    // everyone with badge 0 joins the ready line
    std::queue<int> ready;
    for (int i = 0; i < n; ++i)
        if (waiting[i] == 0) ready.push(i);

    std::vector<int> order;
    while (!ready.empty()) {
        int current = ready.front();
        ready.pop();
        order.push_back(current);
        for (int next : followers[current]) {
            if (--waiting[next] == 0) ready.push(next);
        }
    }

    if (static_cast<int>(order.size()) != n)
        throw std::runtime_error("Dependency cycle detected: some jobs can never become ready");

    return order;
}
CriticalPathResult analyze_critical_path(const std::vector<Job>& jobs) {
    const int n = static_cast<int>(jobs.size());
    std::vector<int> order = topological_order(jobs);  // also catches cycles

    std::unordered_map<int, int> index_of;
    for (int i = 0; i < n; ++i) index_of[jobs[i].id] = i;

    std::vector<JobTiming> t(n);
    int project_length = 0;

    // PASS 1: forward, in legal order
    for (int i : order) {
        int start = 0;
        for (int dep_id : jobs[i].depends_on) {
            int dep = index_of.at(dep_id);
            start = std::max(start, t[dep].earliest_finish);
        }
        t[i].earliest_start = start;
        t[i].earliest_finish = start + jobs[i].duration_min;
        project_length = std::max(project_length, t[i].earliest_finish);
    }

    // PASS 2: backward, in reverse legal order
    for (auto& timing : t) timing.latest_finish = project_length;
    for (auto it = order.rbegin(); it != order.rend(); ++it) {
        int i = *it;
        t[i].latest_start = t[i].latest_finish - jobs[i].duration_min;
        t[i].slack = t[i].latest_start - t[i].earliest_start;
        for (int dep_id : jobs[i].depends_on) {
            int dep = index_of.at(dep_id);
            t[dep].latest_finish = std::min(t[dep].latest_finish, t[i].latest_start);
        }
    }

    return CriticalPathResult{t, project_length};
}