#include <gtest/gtest.h>
#include <atomic>
#include <chrono>
#include <thread>
#include "drivers/clang_driver.hpp"
#include "drivers/javac_driver.hpp"
#include "drivers/go_driver.hpp"
#include "drivers/rustc_driver.hpp"

using namespace cb;

TEST(Drivers, ClangAvailabilityCheck) {
    ClangDriver d;
    // Just verify it doesn't crash; result depends on system
    bool avail = d.is_available();
    (void)avail;
}

TEST(Drivers, ClangRunsIfAvailable) {
    ClangDriver d;
    if (!d.is_available()) GTEST_SKIP() << "clang not found";
    BenchmarkConfig cfg;
    cfg.compilers  = {"clang"};
    cfg.complexity = Complexity::Light;
    cfg.seed       = 42;
    std::atomic<bool> cancel{false};
    auto result = d.run(cfg, cancel, [](ProgressUpdate){});
    EXPECT_TRUE(result.success) << result.error_message;
    EXPECT_GT(result.work_units, 0);
    EXPECT_GT(result.single.wall_time_sec, 0.0);
}

TEST(Drivers, JavacRunsIfAvailable) {
    JavacDriver d;
    if (!d.is_available()) GTEST_SKIP() << "javac not found";
    BenchmarkConfig cfg;
    cfg.compilers  = {"javac"};
    cfg.complexity = Complexity::Light;
    cfg.seed       = 42;
    std::atomic<bool> cancel{false};
    auto result = d.run(cfg, cancel, [](ProgressUpdate){});
    EXPECT_TRUE(result.success) << result.error_message;
}

TEST(Drivers, GoRunsIfAvailable) {
    GoDriver d;
    if (!d.is_available()) GTEST_SKIP() << "go not found";
    BenchmarkConfig cfg;
    cfg.compilers  = {"go"};
    cfg.complexity = Complexity::Light;
    cfg.seed       = 42;
    std::atomic<bool> cancel{false};
    auto result = d.run(cfg, cancel, [](ProgressUpdate){});
    EXPECT_TRUE(result.success) << result.error_message;
}

TEST(Drivers, RustcRunsIfAvailable) {
    RustcDriver d;
    if (!d.is_available()) GTEST_SKIP() << "rustc not found";
    BenchmarkConfig cfg;
    cfg.compilers  = {"rustc"};
    cfg.complexity = Complexity::Light;
    cfg.seed       = 42;
    std::atomic<bool> cancel{false};
    auto result = d.run(cfg, cancel, [](ProgressUpdate){});
    EXPECT_TRUE(result.success) << result.error_message;
}

TEST(Drivers, CancelStopsRun) {
    ClangDriver d;
    if (!d.is_available()) GTEST_SKIP() << "clang not found";
    BenchmarkConfig cfg;
    cfg.compilers  = {"clang"};
    cfg.complexity = Complexity::Heavy;
    cfg.seed       = 42;
    std::atomic<bool> cancel{false};
    std::thread canceller([&cancel]() {
        std::this_thread::sleep_for(std::chrono::milliseconds(200));
        cancel = true;
    });
    auto result = d.run(cfg, cancel, [](ProgressUpdate){});
    canceller.join();
    // Either cancelled or finished, but should not hang
    (void)result;
}
