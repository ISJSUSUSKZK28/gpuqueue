#pragma once
#include <string>
#include <vector>

struct Job {
    int id = 0;
    std::string name;
    int duration_min = 0;          // runtime on a speed-1.0 GPU
    int memory_gb = 0;             // GPU memory it needs
    int deadline_min = -1;         // -1 means "no deadline"
    std::vector<int> depends_on;   // ids of jobs that must finish first
};

struct Gpu {
    int id = 0;
    std::string name;
    int memory_gb = 0;             // oven size
    double speed = 1.0;            // 2.0 = twice as fast as baseline
};