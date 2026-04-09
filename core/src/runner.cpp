#include "runner.hpp"
#include "drivers/clang_driver.hpp"
#include "drivers/javac_driver.hpp"
#include "drivers/go_driver.hpp"
#include "drivers/rustc_driver.hpp"
#include "scorer.hpp"
#include <memory>
#include <chrono>
#include <ctime>
#include <sstream>
#include <iomanip>
#include <thread>

namespace cb {

namespace {

std::string now_iso8601() {
    auto t  = std::time(nullptr);
    auto tm = *std::localtime(&t);
    std::ostringstream ss;
    ss << std::put_time(&tm, "%Y-%m-%dT%H:%M:%S");
    return ss.str();
}

std::unique_ptr<CompilerDriver> make_driver(const std::string& name) {
    if (name == "clang") return std::make_unique<ClangDriver>();
    if (name == "javac") return std::make_unique<JavacDriver>();
    if (name == "go")    return std::make_unique<GoDriver>();
    if (name == "rustc") return std::make_unique<RustcDriver>();
    return nullptr;
}

}  // namespace

BenchmarkRunner::BenchmarkRunner() = default;

BenchmarkRunner::~BenchmarkRunner() {
    cancel();
    if (worker_.joinable()) worker_.join();
}

void BenchmarkRunner::start(const BenchmarkConfig& config,
                            ProgressCallback on_progress,
                            CompletionCallback on_complete) {
    if (running_.load()) return;
    cancel_requested_.store(false);
    running_.store(true);
    if (worker_.joinable()) worker_.join();
    worker_ = std::thread(&BenchmarkRunner::run_thread, this,
                          config, std::move(on_progress), std::move(on_complete));
}

void BenchmarkRunner::cancel() {
    cancel_requested_.store(true);
}

bool BenchmarkRunner::is_running() const {
    return running_.load();
}

void BenchmarkRunner::run_thread(BenchmarkConfig config,
                                 ProgressCallback on_progress,
                                 CompletionCallback on_complete) {
    BenchmarkResult result;
    result.timestamp = now_iso8601();
    result.config    = config;

    double step = config.compilers.empty() ? 1.0 : 1.0 / config.compilers.size();
    double overall = 0.0;

    for (const auto& compiler_name : config.compilers) {
        if (cancel_requested_.load()) {
            on_progress({"", "cancelled", overall, true, true, false});
            break;
        }

        auto driver = make_driver(compiler_name);
        if (!driver || !driver->is_available()) {
            on_progress({compiler_name, "not available, skipping", overall});
            overall += step;
            continue;
        }

        auto compile_result = driver->run(config, cancel_requested_,
            [&on_progress, overall, step, &compiler_name](ProgressUpdate u) {
                u.progress = overall + u.progress * step;
                on_progress(u);
            });

        result.results.push_back(compile_result);
        result.total_score_single += compile_result.score_single;
        result.total_score_multi  += compile_result.score_multi;
        overall += step;
    }

    on_progress({"", "complete", 1.0, true, false, false});
    // on_complete BEFORE running_.store(false): prevents start() from being called
    // while worker_ thread is still alive, which would cause join() on the main thread
    // to block the GTK event loop.
    on_complete(std::move(result));
    running_.store(false);
}

}  // namespace cb
