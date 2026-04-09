#include <gtest/gtest.h>
#include "scorer.hpp"

using namespace cb;

TEST(Scorer, SingleThreadBasic) {
    ProcessMetrics m;
    m.wall_time_sec = 2.0;
    m.peak_rss_mb   = 100;  // memory_efficiency = 1/(100/100) = 1.0
    // score = (1000/2.0) * 1.0 = 500.0
    EXPECT_DOUBLE_EQ(compute_score_single(1000, m), 500.0);
}

TEST(Scorer, SingleThreadHighMemoryReducesScore) {
    ProcessMetrics m;
    m.wall_time_sec = 1.0;
    m.peak_rss_mb   = 200;  // memory_efficiency = 1/(200/100) = 0.5
    // score = (1000/1.0) * 0.5 = 500.0
    EXPECT_DOUBLE_EQ(compute_score_single(1000, m), 500.0);
}

TEST(Scorer, MultiThreadPerfectScaling) {
    ProcessMetrics single_m, multi_m;
    single_m.wall_time_sec = 8.0;
    multi_m.wall_time_sec  = 2.0;   // 4x speedup on 4 cores = perfect
    multi_m.peak_rss_mb    = 100;
    // parallelism_efficiency = 8.0 / (2.0 * 4) = 1.0
    // score = (1000/2.0) * 1.0 * 1.0 = 500.0
    EXPECT_DOUBLE_EQ(compute_score_multi(1000, single_m, multi_m, 4), 500.0);
}

TEST(Scorer, MultiThreadPoorScalingReducesScore) {
    ProcessMetrics single_m, multi_m;
    single_m.wall_time_sec = 8.0;
    multi_m.wall_time_sec  = 6.0;   // only 1.33x speedup on 4 cores
    multi_m.peak_rss_mb    = 100;
    // parallelism_efficiency = 8.0 / (6.0 * 4) = 0.333...
    double score = compute_score_multi(1000, single_m, multi_m, 4);
    EXPECT_NEAR(score, 55.55, 0.01);
}

TEST(Scorer, ZeroWallTimeReturnsZero) {
    ProcessMetrics m;
    m.wall_time_sec = 0.0;
    m.peak_rss_mb   = 100;
    EXPECT_DOUBLE_EQ(compute_score_single(1000, m), 0.0);
}

TEST(Scorer, ZeroRssReturnsZero) {
    ProcessMetrics m;
    m.wall_time_sec = 2.0;
    m.peak_rss_mb   = 0;
    double score = compute_score_single(1000, m);
    EXPECT_DOUBLE_EQ(score, 0.0);
}
