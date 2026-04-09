#include "run_page.hpp"
#include <glib.h>
#include <sstream>
#include <memory>
#include <cmath>

namespace ui {

struct ProgressPayload {
    std::weak_ptr<bool>  alive;   // guards against use-after-free if RunPage is destroyed
    RunPage*             page;
    cb::ProgressUpdate   update;
};

struct CompletionPayload {
    std::weak_ptr<bool>  alive;
    RunPage*             page;
    cb::BenchmarkResult  result;
    std::function<void(cb::BenchmarkResult)> on_complete;
};

RunPage::RunPage(cb::BenchmarkRunner& runner,
                 std::function<void(cb::BenchmarkResult)> on_complete)
    : runner_(runner), on_complete_(std::move(on_complete)) {

    root_ = gtk_box_new(GTK_ORIENTATION_VERTICAL, 12);
    gtk_widget_set_margin_start(root_,  16);
    gtk_widget_set_margin_end(root_,    16);
    gtk_widget_set_margin_top(root_,    16);
    gtk_widget_set_margin_bottom(root_, 16);

    // Compiler selection
    GtkWidget* compilers_label = gtk_label_new("Compilers:");
    gtk_label_set_xalign(GTK_LABEL(compilers_label), 0);
    GtkWidget* compilers_box   = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 12);

    for (const auto& name : {"clang", "javac", "go", "rustc"}) {
        GtkWidget* cb = gtk_check_button_new_with_label(name);
        gtk_check_button_set_active(GTK_CHECK_BUTTON(cb), TRUE);
        compiler_checks_[name] = cb;
        gtk_box_append(GTK_BOX(compilers_box), cb);
    }

    // Complexity slider
    GtkWidget* complexity_label = gtk_label_new("Complexity: Light — Medium — Heavy");
    gtk_label_set_xalign(GTK_LABEL(complexity_label), 0);
    complexity_scale_ = gtk_scale_new_with_range(GTK_ORIENTATION_HORIZONTAL, 0, 2, 1);
    gtk_scale_set_draw_value(GTK_SCALE(complexity_scale_), FALSE);
    gtk_range_set_value(GTK_RANGE(complexity_scale_), 1);  // Medium default

    // Start/Cancel button
    start_btn_ = gtk_button_new_with_label("Start Benchmark");
    g_signal_connect(start_btn_, "clicked", G_CALLBACK(on_start_btn), this);

    // Progress bars per compiler
    GtkWidget* progress_grid = gtk_grid_new();
    gtk_grid_set_row_spacing(GTK_GRID(progress_grid), 4);
    gtk_grid_set_column_spacing(GTK_GRID(progress_grid), 8);
    int row = 0;
    for (const auto& name : {"clang", "javac", "go", "rustc"}) {
        GtkWidget* lbl = gtk_label_new(name);
        gtk_label_set_xalign(GTK_LABEL(lbl), 0);
        GtkWidget* bar = gtk_progress_bar_new();
        gtk_widget_set_hexpand(bar, TRUE);
        gtk_grid_attach(GTK_GRID(progress_grid), lbl, 0, row, 1, 1);
        gtk_grid_attach(GTK_GRID(progress_grid), bar, 1, row, 1, 1);
        progress_bars_[name] = bar;
        ++row;
    }

    // Log area
    log_view_ = gtk_text_view_new();
    gtk_text_view_set_editable(GTK_TEXT_VIEW(log_view_), FALSE);
    gtk_text_view_set_monospace(GTK_TEXT_VIEW(log_view_), TRUE);
    GtkWidget* log_scroll = gtk_scrolled_window_new();
    gtk_scrolled_window_set_child(GTK_SCROLLED_WINDOW(log_scroll), log_view_);
    gtk_widget_set_vexpand(log_scroll, TRUE);
    gtk_widget_set_size_request(log_scroll, -1, 200);

    gtk_box_append(GTK_BOX(root_), compilers_label);
    gtk_box_append(GTK_BOX(root_), compilers_box);
    gtk_box_append(GTK_BOX(root_), complexity_label);
    gtk_box_append(GTK_BOX(root_), complexity_scale_);
    gtk_box_append(GTK_BOX(root_), start_btn_);
    gtk_box_append(GTK_BOX(root_), progress_grid);
    gtk_box_append(GTK_BOX(root_), log_scroll);
}

RunPage::~RunPage() {
    *alive_ = false;  // invalidate any queued g_idle_add callbacks before destruction
}

void RunPage::on_start_btn(GtkButton*, gpointer data) {
    auto* self = static_cast<RunPage*>(data);
    self->on_start_cancel();
}

void RunPage::on_start_cancel() {
    if (runner_.is_running()) {
        runner_.cancel();
        gtk_button_set_label(GTK_BUTTON(start_btn_), "Start Benchmark");
        return;
    }

    // Reset progress bars and log
    for (auto& [name, bar] : progress_bars_)
        gtk_progress_bar_set_fraction(GTK_PROGRESS_BAR(bar), 0.0);
    GtkTextBuffer* buf = gtk_text_view_get_buffer(GTK_TEXT_VIEW(log_view_));
    gtk_text_buffer_set_text(buf, "", -1);

    // Build config
    cb::BenchmarkConfig cfg;
    for (auto& [name, check] : compiler_checks_)
        if (gtk_check_button_get_active(GTK_CHECK_BUTTON(check)))
            cfg.compilers.push_back(name);
    int complexity_val = static_cast<int>(gtk_range_get_value(GTK_RANGE(complexity_scale_)));
    cfg.complexity = static_cast<cb::Complexity>(complexity_val);

    n_active_compilers_ = static_cast<int>(cfg.compilers.size());
    gtk_button_set_label(GTK_BUTTON(start_btn_), "Cancel");

    runner_.start(cfg,
        // Progress callback — called from background thread; dispatch to main thread.
        // alive_ weak_ptr guards against use-after-free if RunPage is destroyed while
        // callbacks are still queued in the idle loop.
        [this](cb::ProgressUpdate update) {
            auto* payload = new ProgressPayload{alive_, this, std::move(update)};
            g_idle_add([](gpointer p) -> gboolean {
                auto* pl = static_cast<ProgressPayload*>(p);
                if (!pl->alive.expired())
                    pl->page->on_progress(std::move(pl->update));
                delete pl;
                return G_SOURCE_REMOVE;
            }, payload);
        },
        // Completion callback
        [this](cb::BenchmarkResult result) {
            auto* payload = new CompletionPayload{alive_, this, std::move(result), on_complete_};
            g_idle_add([](gpointer p) -> gboolean {
                auto* pl = static_cast<CompletionPayload*>(p);
                if (!pl->alive.expired()) {
                    gtk_button_set_label(GTK_BUTTON(pl->page->start_btn_), "Start Benchmark");
                    pl->on_complete(std::move(pl->result));
                }
                delete pl;
                return G_SOURCE_REMOVE;
            }, payload);
        });
}

void RunPage::on_progress(cb::ProgressUpdate update) {
    if (!update.compiler.empty()) {
        if (progress_bars_.count(update.compiler)) {
            // Compute per-compiler fraction from overall progress (0..1 / n_compilers).
            // Each compiler occupies a 1/N slice of the [0, 1] range.
            double per_compiler = 0.0;
            if (n_active_compilers_ > 0) {
                double step = 1.0 / n_active_compilers_;
                double within = std::fmod(update.progress, step);
                // At slice boundaries fmod wraps to ~0; treat as 1.0 (compiler done).
                per_compiler = (within < 1e-9 && update.progress > 0.5 * step)
                               ? 1.0
                               : std::min(within / step, 1.0);
            }
            gtk_progress_bar_set_fraction(GTK_PROGRESS_BAR(progress_bars_[update.compiler]),
                                          per_compiler);
        }
        append_log("[" + update.compiler + "] " + update.message);
    }
}

void RunPage::append_log(const std::string& msg) {
    GtkTextBuffer* buf = gtk_text_view_get_buffer(GTK_TEXT_VIEW(log_view_));
    GtkTextIter end;
    gtk_text_buffer_get_end_iter(buf, &end);
    gtk_text_buffer_insert(buf, &end, (msg + "\n").c_str(), -1);
    // Auto-scroll to bottom
    gtk_text_view_scroll_mark_onscreen(GTK_TEXT_VIEW(log_view_),
        gtk_text_buffer_get_insert(buf));
}

}  // namespace ui
