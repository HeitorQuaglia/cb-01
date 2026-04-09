#include "results_page.hpp"
#include <sstream>
#include <iomanip>
#include <algorithm>

namespace ui {

ResultsPage::ResultsPage() {
    root_ = gtk_box_new(GTK_ORIENTATION_VERTICAL, 12);
    gtk_widget_set_margin_start(root_,  16);
    gtk_widget_set_margin_end(root_,    16);
    gtk_widget_set_margin_top(root_,    16);
    gtk_widget_set_margin_bottom(root_, 16);

    // Score headline
    GtkWidget* score_box      = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 24);
    score_single_label_       = gtk_label_new("Single: —");
    score_multi_label_        = gtk_label_new("Multi: —");

    auto make_big_label = [](GtkWidget* lbl) {
        PangoAttrList* attrs = pango_attr_list_new();
        pango_attr_list_insert(attrs, pango_attr_scale_new(2.0));
        gtk_label_set_attributes(GTK_LABEL(lbl), attrs);
        pango_attr_list_unref(attrs);
    };
    make_big_label(score_single_label_);
    make_big_label(score_multi_label_);
    gtk_box_append(GTK_BOX(score_box), score_single_label_);
    gtk_box_append(GTK_BOX(score_box), score_multi_label_);

    // Per-compiler details list
    results_list_ = gtk_list_box_new();
    GtkWidget* list_scroll = gtk_scrolled_window_new();
    gtk_scrolled_window_set_child(GTK_SCROLLED_WINDOW(list_scroll), results_list_);
    gtk_widget_set_vexpand(list_scroll, TRUE);

    // Bar chart
    chart_ = gtk_drawing_area_new();
    gtk_widget_set_size_request(chart_, -1, 220);
    gtk_drawing_area_set_draw_func(GTK_DRAWING_AREA(chart_), draw_bar_chart, this, nullptr);

    gtk_box_append(GTK_BOX(root_), score_box);
    gtk_box_append(GTK_BOX(root_), gtk_separator_new(GTK_ORIENTATION_HORIZONTAL));
    gtk_box_append(GTK_BOX(root_), list_scroll);
    gtk_box_append(GTK_BOX(root_), gtk_label_new("Compilation Time (seconds)"));
    gtk_box_append(GTK_BOX(root_), chart_);
}

void ResultsPage::show_result(const cb::BenchmarkResult& result) {
    current_ = result;

    // Update score labels
    std::ostringstream ss;
    ss << "Single: " << std::fixed << std::setprecision(1) << result.total_score_single;
    gtk_label_set_text(GTK_LABEL(score_single_label_), ss.str().c_str());
    ss.str("");
    ss << "Multi: " << result.total_score_multi;
    gtk_label_set_text(GTK_LABEL(score_multi_label_), ss.str().c_str());

    // Rebuild detail rows
    GtkWidget* child;
    while ((child = gtk_widget_get_first_child(results_list_)) != nullptr)
        gtk_list_box_remove(GTK_LIST_BOX(results_list_), child);

    for (const auto& r : result.results) {
        std::ostringstream row;
        row << r.compiler
            << "  |  Single " << std::fixed << std::setprecision(2) << r.single.wall_time_sec << "s"
            << "  Multi "     << r.multi.wall_time_sec << "s"
            << "  Peak RSS: " << r.single.peak_rss_mb << "MB"
            << "  Score: "    << std::setprecision(1) << r.score_single << " / " << r.score_multi;
        GtkWidget* lbl = gtk_label_new(row.str().c_str());
        gtk_label_set_xalign(GTK_LABEL(lbl), 0);
        gtk_list_box_append(GTK_LIST_BOX(results_list_), lbl);
    }

    gtk_widget_queue_draw(chart_);
}

void ResultsPage::draw_bar_chart(GtkDrawingArea*, cairo_t* cr, int w, int h, gpointer data) {
    auto* self = static_cast<ResultsPage*>(data);
    if (self->current_.results.empty()) return;

    cairo_set_source_rgb(cr, 0.15, 0.15, 0.15);
    cairo_paint(cr);

    int n = static_cast<int>(self->current_.results.size());
    double max_time = 0;
    for (auto& r : self->current_.results)
        max_time = std::max(max_time, std::max(r.single.wall_time_sec, r.multi.wall_time_sec));
    if (max_time <= 0) return;

    double bar_w    = static_cast<double>(w) / (n * 2 + 1);
    double padding  = bar_w * 0.1;
    double usable_h = h - 40;

    for (int i = 0; i < n; ++i) {
        auto& r       = self->current_.results[i];
        double x_base = bar_w + i * bar_w * 2;

        // Single bar (blue)
        double h_single = (r.single.wall_time_sec / max_time) * usable_h;
        cairo_set_source_rgb(cr, 0.3, 0.6, 1.0);
        cairo_rectangle(cr, x_base, h - 30 - h_single, bar_w - padding, h_single);
        cairo_fill(cr);

        // Multi bar (orange)
        double h_multi = (r.multi.wall_time_sec / max_time) * usable_h;
        cairo_set_source_rgb(cr, 1.0, 0.6, 0.1);
        cairo_rectangle(cr, x_base + bar_w, h - 30 - h_multi, bar_w - padding, h_multi);
        cairo_fill(cr);

        // Label
        cairo_set_source_rgb(cr, 0.9, 0.9, 0.9);
        cairo_move_to(cr, x_base, h - 10);
        cairo_show_text(cr, r.compiler.c_str());
    }
}

}  // namespace ui
