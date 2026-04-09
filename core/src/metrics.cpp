#include "metrics.hpp"
#include <fstream>
#include <sstream>
#include <chrono>
#include <thread>
#include <filesystem>

namespace fs = std::filesystem;
using namespace std::chrono;

namespace cb {

std::vector<pid_t> collect_process_tree(pid_t pid) {
    std::vector<pid_t> result;
    std::vector<pid_t> queue = {pid};
    while (!queue.empty()) {
        pid_t cur = queue.back();
        queue.pop_back();
        result.push_back(cur);
        // Read /proc/<pid>/task/<tid>/children for each thread
        std::string task_dir = "/proc/" + std::to_string(cur) + "/task";
        if (!fs::exists(task_dir)) continue;
        for (auto& tid_entry : fs::directory_iterator(task_dir)) {
            std::string children_path = tid_entry.path().string() + "/children";
            std::ifstream f(children_path);
            if (!f) continue;
            pid_t child;
            while (f >> child) queue.push_back(child);
        }
    }
    return result;
}

// Returns {cpu_time_sec, rss_mb} for a single PID
static std::pair<double, uint64_t> read_pid_stats(pid_t pid) {
    double cpu = 0.0;
    uint64_t rss = 0;

    std::ifstream stat("/proc/" + std::to_string(pid) + "/stat");
    if (stat) {
        std::string line;
        std::getline(stat, line);
        // Fields 14 (utime) and 15 (stime) are 0-indexed at positions 13, 14
        std::istringstream ss(line);
        std::string token;
        for (int i = 0; i < 14; ++i) ss >> token;
        long utime, stime;
        ss >> utime >> stime;
        long clk = sysconf(_SC_CLK_TCK);
        if (clk > 0) cpu = static_cast<double>(utime + stime) / clk;
    }

    std::ifstream status("/proc/" + std::to_string(pid) + "/status");
    if (status) {
        std::string line;
        while (std::getline(status, line)) {
            if (line.rfind("VmRSS:", 0) == 0) {
                std::istringstream ss(line.substr(6));
                uint64_t kb;
                ss >> kb;
                rss = (kb + 1023) / 1024;  // round up so sub-MB processes show as 1 MB
                break;
            }
        }
    }
    return {cpu, rss};
}

ProcessMetrics sample_process_tree(pid_t root_pid) {
    ProcessMetrics m;
    for (pid_t pid : collect_process_tree(root_pid)) {
        auto [cpu, rss] = read_pid_stats(pid);
        m.cpu_time_sec  += cpu;
        m.peak_rss_mb   += rss;
    }
    return m;
}

// Returns true if the process is alive and not a zombie.
static bool process_is_running(pid_t pid) {
    std::string stat_path = "/proc/" + std::to_string(pid) + "/stat";
    std::ifstream f(stat_path);
    if (!f) return false;
    std::string line;
    std::getline(f, line);
    // Format: pid (comm) state ...
    // Find the last ')' to skip the comm field which may contain spaces/parens
    auto pos = line.rfind(')');
    if (pos == std::string::npos || pos + 2 >= line.size()) return false;
    char state = line[pos + 2];
    return state != 'Z' && state != 'X' && state != 'x';
}

ProcessMetrics monitor_process(pid_t root_pid, const std::atomic<bool>& stop) {
    auto wall_start = steady_clock::now();
    ProcessMetrics peak;

    while (!stop.load()) {
        // Check if process still exists and is not a zombie
        if (!process_is_running(root_pid)) break;

        ProcessMetrics sample = sample_process_tree(root_pid);
        if (sample.peak_rss_mb > peak.peak_rss_mb) peak.peak_rss_mb = sample.peak_rss_mb;
        peak.cpu_time_sec = sample.cpu_time_sec;

        std::this_thread::sleep_for(milliseconds(100));
    }

    peak.wall_time_sec = duration<double>(steady_clock::now() - wall_start).count();
    return peak;
}

}  // namespace cb
