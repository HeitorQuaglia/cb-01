#pragma once
#include <gtk/gtk.h>
#include "benchmark.hpp"

namespace ui {

class ResultsPage {
public:
    ResultsPage();
    GtkWidget* widget() const { return root_; }
    void show_result(const cb::BenchmarkResult& result);

private:
    GtkWidget* root_;
    GtkWidget* score_single_label_;
    GtkWidget* score_multi_label_;
    GtkWidget* results_list_;
    GtkWidget* chart_;

    cb::BenchmarkResult current_;

    static void draw_bar_chart(GtkDrawingArea*, cairo_t*, int, int, gpointer);
};

}  // namespace ui
