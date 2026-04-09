#pragma once
#include "benchmark.hpp"
#include "metrics.hpp"
#include <signal.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>
#include <cstdlib>
#include <atomic>
#include <string>
#include <vector>

// POSIX global: declared in unistd.h with _GNU_SOURCE, but ensure visibility
extern "C" { extern char** environ; }

namespace cb {
namespace detail {

// Returns true if `program` exists in PATH
inline bool program_in_path(const std::string& program) {
    return std::system(("which " + program + " >/dev/null 2>&1").c_str()) == 0;
}

// Run a command with optional env overrides, monitor metrics, return them.
// argv[0] must be the executable name (resolved via PATH).
// env_extras: pairs of {"KEY", "VALUE"} prepended to the environment.
struct RunResult {
    bool success = false;
    ProcessMetrics metrics;
    std::string error;
};

inline RunResult run_monitored(const std::vector<std::string>& argv,
                               const std::vector<std::pair<std::string,std::string>>& env_extras,
                               const std::string& working_dir,
                               std::atomic<bool>& cancel_requested) {
    // Build argv array
    std::vector<const char*> c_argv;
    for (auto& a : argv) c_argv.push_back(a.c_str());
    c_argv.push_back(nullptr);

    // Build env
    std::vector<std::string> env_strings;
    for (auto& kv : env_extras)
        env_strings.push_back(kv.first + "=" + kv.second);
    // Inherit existing environment (environ is a POSIX global, access via ::environ)
    for (char** e = ::environ; *e; ++e) env_strings.push_back(*e);
    std::vector<const char*> c_env;
    for (auto& s : env_strings) c_env.push_back(s.c_str());
    c_env.push_back(nullptr);

    pid_t child = fork();
    if (child < 0) return {false, {}, "fork() failed"};
    if (child == 0) {
        if (!working_dir.empty()) chdir(working_dir.c_str());
        execvpe(c_argv[0], const_cast<char**>(c_argv.data()), const_cast<char**>(c_env.data()));
        _exit(127);
    }

    // monitor_process returns when cancel_requested=true or /proc/[pid] disappears
    ProcessMetrics metrics = monitor_process(child, cancel_requested);

    if (cancel_requested.load()) {
        kill(child, SIGTERM);  // request termination
    }
    int status;
    waitpid(child, &status, 0);  // always reap to avoid zombies

    bool ok = WIFEXITED(status) && WEXITSTATUS(status) == 0;
    return {ok, metrics, ok ? "" : "compiler exited with code " + std::to_string(WEXITSTATUS(status))};
}

}  // namespace detail
}  // namespace cb
