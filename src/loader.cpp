#include "gpuqueue/loader.hpp"
#include <fstream>
#include <set>
#include <stdexcept>
#include <nlohmann/json.hpp>

using json = nlohmann::json;

static json read_json_file(const std::string& path) {
    std::ifstream file(path);
    if (!file) throw std::runtime_error("Cannot open file: " + path);
    return json::parse(file);
}

static void validate_jobs(const std::vector<Job>& jobs) {
    std::set<int> ids;
    for (const auto& j : jobs) {
        if (!ids.insert(j.id).second)
            throw std::runtime_error("Duplicate job id: " + std::to_string(j.id));
        if (j.duration_min <= 0)
            throw std::runtime_error("Job " + j.name + " has non-positive duration");
        if (j.memory_gb <= 0)
            throw std::runtime_error("Job " + j.name + " has non-positive memory");
    }
    for (const auto& j : jobs) {
        for (int dep : j.depends_on) {
            if (dep == j.id)
                throw std::runtime_error("Job " + j.name + " depends on itself");
            if (ids.count(dep) == 0)
                throw std::runtime_error("Job " + j.name + " depends on unknown id " + std::to_string(dep));
        }
    }
}

static void validate_gpus(const std::vector<Gpu>& gpus) {
    std::set<int> ids;
    for (const auto& g : gpus) {
        if (!ids.insert(g.id).second)
            throw std::runtime_error("Duplicate GPU id: " + std::to_string(g.id));
        if (g.memory_gb <= 0)
            throw std::runtime_error("GPU " + g.name + " has non-positive memory");
        if (g.speed <= 0.0)
            throw std::runtime_error("GPU " + g.name + " has non-positive speed");
    }
}

std::vector<Job> load_jobs(const std::string& path) {
    json data = read_json_file(path);
    std::vector<Job> jobs;
    for (const auto& item : data.at("jobs")) {
        Job j;
        j.id = item.at("id").get<int>();
        j.name = item.at("name").get<std::string>();
        j.duration_min = item.at("duration_min").get<int>();
        j.memory_gb = item.at("memory_gb").get<int>();
        j.deadline_min = item.value("deadline_min", -1);
        j.depends_on = item.value("depends_on", std::vector<int>{});
        jobs.push_back(j);
    }
    validate_jobs(jobs);
    return jobs;
}

std::vector<Gpu> load_gpus(const std::string& path) {
    json data = read_json_file(path);
    std::vector<Gpu> gpus;
    for (const auto& item : data.at("gpus")) {
        Gpu g;
        g.id = item.at("id").get<int>();
        g.name = item.at("name").get<std::string>();
        g.memory_gb = item.at("memory_gb").get<int>();
        g.speed = item.at("speed").get<double>();
        gpus.push_back(g);
    }
    validate_gpus(gpus);
    return gpus;
}