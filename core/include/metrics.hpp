#pragma once
#include "benchmark.hpp"
#include <sys/types.h>
#include <atomic>
#include <vector>

namespace cb {

// Returns all PIDs in the process tree rooted at pid (BFS via /proc/pid/task/children).
std::vector<pid_t> collect_process_tree(pid_t pid);

// Sample the current RSS and CPU times summed over the process tree.
ProcessMetrics sample_process_tree(pid_t root_pid);

// Block until stop is set or root_pid exits, sampling every 100ms.
// Returns accumulated metrics (peak RSS, total CPU time, wall clock).
ProcessMetrics monitor_process(pid_t root_pid, const std::atomic<bool>& stop);

}  // namespace cb
