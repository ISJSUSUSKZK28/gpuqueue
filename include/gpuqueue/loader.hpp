#pragma once
#include <string>
#include <vector>
#include "gpuqueue/types.hpp"

std::vector<Job> load_jobs(const std::string& path);
std::vector<Gpu> load_gpus(const std::string& path);