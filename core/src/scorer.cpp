#include "scorer.hpp"

namespace cb {

double compute_score_single(int work_units, const ProcessMetrics& m) {
    if (m.wall_time_sec <= 0.0) return 0.0;
    if (m.peak_rss_mb == 0)     return 0.0;
    double throughput        = static_cast<double>(work_units) / m.wall_time_sec;
    double memory_efficiency = 1.0 / (static_cast<double>(m.peak_rss_mb) / 100.0);
    return throughput * memory_efficiency;
}

double compute_score_multi(int work_units,
                           const ProcessMetrics& single_m,
                           const ProcessMetrics& multi_m,
                           int n_cores) {
    if (multi_m.wall_time_sec <= 0.0) return 0.0;
    if (multi_m.peak_rss_mb == 0)     return 0.0;
    double throughput             = static_cast<double>(work_units) / multi_m.wall_time_sec;
    double parallelism_efficiency = single_m.wall_time_sec /
                                    (multi_m.wall_time_sec * static_cast<double>(n_cores));
    double memory_efficiency      = 1.0 / (static_cast<double>(multi_m.peak_rss_mb) / 100.0);
    return throughput * parallelism_efficiency * memory_efficiency;
}

}  // namespace cb
