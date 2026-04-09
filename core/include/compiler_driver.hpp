#pragma once
#include "benchmark.hpp"
#include <atomic>

namespace cb {

struct CompilerDriver {
    virtual ~CompilerDriver() = default;
    virtual std::string name() const = 0;
    virtual bool is_available() const = 0;
    virtual CompileResult run(
        const BenchmarkConfig& config,
        std::atomic<bool>& cancel_requested,
        const ProgressCallback& on_progress
    ) = 0;
};

}  // namespace cb
