#pragma once
#include "benchmark.hpp"
#include <atomic>
#include <thread>

namespace cb {

class BenchmarkRunner {
public:
    BenchmarkRunner();
    ~BenchmarkRunner();

    void start(const BenchmarkConfig& config,
               ProgressCallback on_progress,
               CompletionCallback on_complete);

    void cancel();
    bool is_running() const;

private:
    void run_thread(BenchmarkConfig config,
                    ProgressCallback on_progress,
                    CompletionCallback on_complete);

    std::atomic<bool> cancel_requested_{false};
    std::atomic<bool> running_{false};
    std::thread worker_;
};

}  // namespace cb
