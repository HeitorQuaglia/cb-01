#include "drivers/javac_driver.hpp"
#include "codegen/codegen.hpp"
#include "scorer.hpp"
#include "driver_helpers.hpp"
#include <filesystem>
#include <thread>

namespace fs = std::filesystem;
namespace cb {

bool JavacDriver::is_available() const { return detail::program_in_path("javac"); }

CompileResult JavacDriver::run(const BenchmarkConfig& cfg,
                               std::atomic<bool>& cancel,
                               const ProgressCallback& progress) {
    CompileResult result;
    result.compiler = "javac";

    auto gen = generate_java(cfg.complexity, cfg.seed);
    result.work_units = gen.line_count;

    int n_cores = static_cast<int>(std::thread::hardware_concurrency());

    // Single-thread: compile each .java file separately, in serial
    // Files live in dir/bench/ (package bench; requires this structure)
    progress({"javac", "single-thread run...", 0.1});
    std::vector<std::string> java_files;
    std::string pkg_dir = gen.source_dir + "/bench";
    for (auto& e : fs::directory_iterator(pkg_dir))
        if (e.path().extension() == ".java") java_files.push_back(e.path().string());

    ProcessMetrics single_accum;
    bool single_ok = true;
    for (auto& jf : java_files) {
        if (cancel.load()) { single_ok = false; break; }
        auto r = detail::run_monitored({"javac", jf}, {}, gen.source_dir, cancel);
        if (!r.success) { single_ok = false; result.error_message = r.error; break; }
        single_accum.wall_time_sec += r.metrics.wall_time_sec;
        single_accum.cpu_time_sec  += r.metrics.cpu_time_sec;
        if (r.metrics.peak_rss_mb > single_accum.peak_rss_mb)
            single_accum.peak_rss_mb = r.metrics.peak_rss_mb;
    }
    if (!single_ok || cancel.load()) { cleanup_codegen(gen.source_dir); return result; }
    result.single = single_accum;

    // Multi-thread: pass all files in one invocation (javac parallelizes internally)
    auto gen2 = generate_java(cfg.complexity, cfg.seed);
    std::string pkg_dir2 = gen2.source_dir + "/bench";
    std::vector<std::string> all_files_cmd = {"javac"};
    for (auto& e : fs::directory_iterator(pkg_dir2))
        if (e.path().extension() == ".java") all_files_cmd.push_back(e.path().string());

    progress({"javac", "multi-thread run...", 0.5});
    auto r2 = detail::run_monitored(all_files_cmd, {}, gen2.source_dir, cancel);
    cleanup_codegen(gen.source_dir);
    cleanup_codegen(gen2.source_dir);

    if (!r2.success || cancel.load()) { result.error_message = r2.error; return result; }
    result.multi        = r2.metrics;
    result.score_single = compute_score_single(result.work_units, result.single);
    result.score_multi  = compute_score_multi(result.work_units, result.single, result.multi, n_cores);
    result.success      = true;
    progress({"javac", "done", 1.0});
    return result;
}

}  // namespace cb
