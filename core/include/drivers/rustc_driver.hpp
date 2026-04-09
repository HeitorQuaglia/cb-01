#pragma once
#include "compiler_driver.hpp"
namespace cb { struct RustcDriver : CompilerDriver {
    std::string name() const override { return "rustc"; }
    bool is_available() const override;
    CompileResult run(const BenchmarkConfig&, std::atomic<bool>&, const ProgressCallback&) override;
}; }
