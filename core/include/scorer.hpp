#pragma once
#include "benchmark.hpp"

namespace cb {

// Single-thread score: (work_units / wall_time_sec) * (1 / (peak_rss_mb / 100.0))
// Returns 0 if wall_time_sec == 0 or peak_rss_mb == 0.
double compute_score_single(int work_units, const ProcessMetrics& m);

// Multi-thread score: throughput * parallelism_efficiency * memory_efficiency
// parallelism_efficiency = single_wall / (multi_wall * n_cores)  [1.0 = perfect linear scaling]
// Returns 0 if multi_wall == 0 or multi peak_rss_mb == 0.
double compute_score_multi(int work_units,
                           const ProcessMetrics& single_m,
                           const ProcessMetrics& multi_m,
                           int n_cores);

}  // namespace cb
