#include <gtest/gtest.h>
#include <unistd.h>
#include <sys/wait.h>
#include <csignal>
#include <thread>
#include <chrono>
#include "metrics.hpp"

using namespace cb;

TEST(Metrics, CollectsCurrentProcessInTree) {
    pid_t pid  = getpid();
    auto tree  = collect_process_tree(pid);
    ASSERT_FALSE(tree.empty());
    EXPECT_EQ(tree[0], pid);
}

TEST(Metrics, MonitorsShortChildProcess) {
    pid_t child = fork();
    ASSERT_NE(child, -1);
    if (child == 0) {
        // Child: sleep for 500ms — guarantees at least 4 samples at 100ms interval,
        // even on the fastest machines. CPU burn is unreliable due to compiler optimizations.
        struct timespec ts{0, 500'000'000L};
        nanosleep(&ts, nullptr);
        _exit(0);
    }
    std::atomic<bool> stop{false};
    ProcessMetrics m = monitor_process(child, stop);
    int status;
    waitpid(child, &status, 0);

    EXPECT_GT(m.wall_time_sec, 0.3);  // at least 300ms wall time
    EXPECT_GT(m.peak_rss_mb,   0u);
}

TEST(Metrics, StopFlagHaltsMonitor) {
    // Start a long-running child, stop monitoring early
    pid_t child = fork();
    ASSERT_NE(child, -1);
    if (child == 0) {
        sleep(10);
        _exit(0);
    }
    std::atomic<bool> stop{false};
    std::thread stopper([&stop]() {
        std::this_thread::sleep_for(std::chrono::milliseconds(150));
        stop = true;
    });
    ProcessMetrics m = monitor_process(child, stop);
    stopper.join();
    kill(child, SIGTERM);
    waitpid(child, nullptr, 0);

    // We stopped after ~150ms; wall time should be < 1s
    EXPECT_LT(m.wall_time_sec, 1.0);
}
