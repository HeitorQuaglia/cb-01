#include <gtest/gtest.h>
#include <future>
#include <chrono>
#include <thread>
#include "runner.hpp"
#include "drivers/clang_driver.hpp"

using namespace cb;
using namespace std::chrono_literals;

TEST(Runner, IsNotRunningInitially) {
    BenchmarkRunner r;
    EXPECT_FALSE(r.is_running());
}

TEST(Runner, CompletionCallbackCalled) {
    BenchmarkRunner r;
    BenchmarkConfig cfg;
    cfg.compilers  = {};  // no compilers = immediate completion
    cfg.complexity = Complexity::Light;

    std::promise<BenchmarkResult> promise;
    auto future = promise.get_future();

    r.start(cfg, [](ProgressUpdate){},
            [&promise](BenchmarkResult res) { promise.set_value(std::move(res)); });

    ASSERT_EQ(future.wait_for(2s), std::future_status::ready);
    EXPECT_FALSE(r.is_running());
}

TEST(Runner, CancelStopsRun) {
    ClangDriver d;
    if (!d.is_available()) GTEST_SKIP() << "clang not installed";

    BenchmarkRunner r;
    BenchmarkConfig cfg;
    cfg.compilers  = {"clang"};
    cfg.complexity = Complexity::Heavy;

    std::atomic<bool> completed{false};
    r.start(cfg, [](ProgressUpdate){},
            [&completed](BenchmarkResult) { completed = true; });

    std::this_thread::sleep_for(300ms);
    r.cancel();

    // Wait for thread to actually finish
    std::this_thread::sleep_for(2s);
    EXPECT_FALSE(r.is_running());
}
