#pragma once
#include "compiler_driver.hpp"
namespace cb { struct GoDriver : CompilerDriver {
    std::string name() const override { return "go"; }
    bool is_available() const override;
    CompileResult run(const BenchmarkConfig&, std::atomic<bool>&, const ProgressCallback&) override;
}; }
