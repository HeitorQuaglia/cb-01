#include "drivers/clang_driver.hpp"
#include "codegen/codegen.hpp"
#include "scorer.hpp"
#include "driver_helpers.hpp"
#include <thread>

namespace cb {

bool ClangDriver::is_available() const {
    return detail::program_in_path("clang++") && detail::program_in_path("make");
}

CompileResult ClangDriver::run(const BenchmarkConfig& cfg,
                               std::atomic<bool>& cancel,
                               const ProgressCallback& progress) {
    CompileResult result;
    result.compiler = "clang";

    auto gen = generate_clang(cfg.complexity, cfg.seed);
    result.work_units = gen.line_count;

    int n_cores = static_cast<int>(std::thread::hardware_concurrency());

    // Single-thread run; pass CXX=clang++ so the Makefile uses clang++ not g++
    progress({"clang", "single-thread run...", 0.1});
    auto r1 = detail::run_monitored({"make", "-C", gen.source_dir, "-j1"},
                                    {{"CXX", "clang++"}}, gen.source_dir, cancel);
    if (!r1.success || cancel.load()) {
        cleanup_codegen(gen.source_dir);
        result.error_message = r1.error;
        return result;
    }
    result.single = r1.metrics;

    // Multi-thread run — regenerate to avoid cached objects
    auto gen2 = generate_clang(cfg.complexity, cfg.seed);
    progress({"clang", "multi-thread run...", 0.5});
    auto r2 = detail::run_monitored({"make", "-C", gen2.source_dir, "-j" + std::to_string(n_cores)},
                                    {{"CXX", "clang++"}}, gen2.source_dir, cancel);
    cleanup_codegen(gen.source_dir);
    cleanup_codegen(gen2.source_dir);

    if (!r2.success || cancel.load()) { result.error_message = r2.error; return result; }
    result.multi = r2.metrics;

    result.score_single = compute_score_single(result.work_units, result.single);
    result.score_multi  = compute_score_multi(result.work_units, result.single, result.multi, n_cores);
    result.success      = true;
    progress({"clang", "done", 1.0});
    return result;
}

}  // namespace cb
