#include "drivers/go_driver.hpp"
#include "codegen/codegen.hpp"
#include "scorer.hpp"
#include "driver_helpers.hpp"
#include <thread>

namespace cb {

bool GoDriver::is_available() const { return detail::program_in_path("go"); }

CompileResult GoDriver::run(const BenchmarkConfig& cfg,
                            std::atomic<bool>& cancel,
                            const ProgressCallback& progress) {
    CompileResult result;
    result.compiler = "go";
    int n_cores = static_cast<int>(std::thread::hardware_concurrency());

    auto gen = generate_go(cfg.complexity, cfg.seed);
    result.work_units = gen.line_count;

    progress({"go", "single-thread run...", 0.1});
    auto r1 = detail::run_monitored({"go", "build", "./..."},
                                    {{"GOMAXPROCS", "1"}}, gen.source_dir, cancel);
    if (!r1.success || cancel.load()) {
        cleanup_codegen(gen.source_dir);
        result.error_message = r1.error;
        return result;
    }
    result.single = r1.metrics;

    auto gen2 = generate_go(cfg.complexity, cfg.seed);
    progress({"go", "multi-thread run...", 0.5});
    auto r2 = detail::run_monitored({"go", "build", "./..."},
                                    {{"GOMAXPROCS", std::to_string(n_cores)}},
                                    gen2.source_dir, cancel);
    cleanup_codegen(gen.source_dir);
    cleanup_codegen(gen2.source_dir);

    if (!r2.success || cancel.load()) { result.error_message = r2.error; return result; }
    result.multi        = r2.metrics;
    result.score_single = compute_score_single(result.work_units, result.single);
    result.score_multi  = compute_score_multi(result.work_units, result.single, result.multi, n_cores);
    result.success      = true;
    progress({"go", "done", 1.0});
    return result;
}

}  // namespace cb
