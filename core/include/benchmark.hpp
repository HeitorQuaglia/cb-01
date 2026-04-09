#pragma once
#include <string>
#include <vector>
#include <functional>
#include <atomic>

namespace cb {

enum class Complexity { Light, Medium, Heavy };

struct BenchmarkConfig {
    std::vector<std::string> compilers;  // "clang", "javac", "go", "rustc"
    Complexity complexity = Complexity::Medium;
    uint64_t seed = 42;
};

struct ProcessMetrics {
    double wall_time_sec  = 0.0;
    double cpu_time_sec   = 0.0;
    uint64_t peak_rss_mb  = 0;
};

struct CompileResult {
    std::string compiler;
    bool success           = false;
    int work_units         = 0;   // lines of generated source
    ProcessMetrics single;
    ProcessMetrics multi;
    double score_single    = 0.0;
    double score_multi     = 0.0;
    std::string error_message;
};

struct BenchmarkResult {
    int id                       = 0;   // set by DB on load; 0 = unsaved
    std::string timestamp;              // ISO-8601, e.g. "2026-04-09T14:30:00"
    BenchmarkConfig config;
    std::vector<CompileResult> results;
    double total_score_single    = 0.0;
    double total_score_multi     = 0.0;
};

// Sent from runner thread to UI via g_idle_add()
struct ProgressUpdate {
    std::string compiler;   // which compiler is currently running
    std::string message;    // log line
    double progress;        // 0.0-1.0 overall
    bool done        = false;
    bool cancelled   = false;
    bool error       = false;
};

using ProgressCallback   = std::function<void(ProgressUpdate)>;
using CompletionCallback = std::function<void(BenchmarkResult)>;

}  // namespace cb
