#pragma once
#include <gtk/gtk.h>
#include "runner.hpp"
#include "benchmark.hpp"
#include <functional>
#include <map>
#include <memory>

namespace ui {

class RunPage {
public:
    RunPage(cb::BenchmarkRunner& runner,
            std::function<void(cb::BenchmarkResult)> on_complete);
    ~RunPage();
    GtkWidget* widget() const { return root_; }

private:
    GtkWidget* root_;
    std::map<std::string, GtkWidget*> compiler_checks_;
    GtkWidget* complexity_scale_;
    GtkWidget* start_btn_;
    GtkWidget* log_view_;
    std::map<std::string, GtkWidget*> progress_bars_;

    cb::BenchmarkRunner& runner_;
    std::function<void(cb::BenchmarkResult)> on_complete_;
    std::shared_ptr<bool> alive_{std::make_shared<bool>(true)};  // lifetime token for g_idle_add
    int n_active_compilers_ = 0;  // count of selected compilers for per-compiler progress

    void on_start_cancel();
    void append_log(const std::string& msg);
    void on_progress(cb::ProgressUpdate update);

    static void on_start_btn(GtkButton*, gpointer);
};

}  // namespace ui
