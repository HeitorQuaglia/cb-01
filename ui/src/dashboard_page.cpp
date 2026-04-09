#include "dashboard_page.hpp"
#include <cairo.h>
#include <fstream>
#include <nlohmann/json.hpp>
#include <sstream>
#include <iomanip>

using json = nlohmann::json;
namespace ui {

// Run history is backed by DashboardPage::runs_ (vector). Each refresh() rebuilds
// the GtkListBox rows from scratch. Row index maps 1:1 to runs_ index.

DashboardPage::DashboardPage(cb::Database& db) : db_(db) {
    root_         = gtk_box_new(GTK_ORIENTATION_VERTICAL, 6);
    gtk_widget_set_margin_start(root_, 12);
    gtk_widget_set_margin_end(root_,  12);
    gtk_widget_set_margin_top(root_,  12);
    gtk_widget_set_margin_bottom(root_, 12);

    // Action bar
    GtkWidget* action_bar = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 6);
    delete_btn_ = gtk_button_new_with_label("Delete Selected");
    export_btn_ = gtk_button_new_with_label("Export JSON");
    gtk_box_append(GTK_BOX(action_bar), delete_btn_);
    gtk_box_append(GTK_BOX(action_bar), export_btn_);
    g_signal_connect(delete_btn_, "clicked", G_CALLBACK(on_delete_btn), this);
    g_signal_connect(export_btn_, "clicked", G_CALLBACK(on_export_btn), this);

    // Run list (simple GtkListBox for now — GtkColumnView requires GListModel)
    list_box_   = gtk_list_box_new();
    GtkWidget* scroll = gtk_scrolled_window_new();
    gtk_scrolled_window_set_child(GTK_SCROLLED_WINDOW(scroll), list_box_);
    gtk_widget_set_vexpand(scroll, TRUE);

    // Score trend chart
    drawing_area_ = gtk_drawing_area_new();
    gtk_widget_set_size_request(drawing_area_, -1, 200);
    gtk_drawing_area_set_draw_func(GTK_DRAWING_AREA(drawing_area_), draw_chart, this, nullptr);

    gtk_box_append(GTK_BOX(root_), action_bar);
    gtk_box_append(GTK_BOX(root_), scroll);
    gtk_box_append(GTK_BOX(root_), gtk_label_new("Score Trend"));
    gtk_box_append(GTK_BOX(root_), drawing_area_);

    refresh();
}

void DashboardPage::refresh() {
    runs_ = db_.load_all_runs();

    // Clear list
    GtkWidget* child;
    while ((child = gtk_widget_get_first_child(list_box_)) != nullptr)
        gtk_list_box_remove(GTK_LIST_BOX(list_box_), child);

    for (const auto& run : runs_) {
        std::ostringstream label;
        label << run.timestamp
              << "  |  Single: " << std::fixed << std::setprecision(1) << run.total_score_single
              << "  |  Multi: " << run.total_score_multi;
        GtkWidget* row = gtk_label_new(label.str().c_str());
        gtk_label_set_xalign(GTK_LABEL(row), 0.0f);
        gtk_list_box_append(GTK_LIST_BOX(list_box_), row);
    }

    gtk_widget_queue_draw(drawing_area_);
}

void DashboardPage::draw_chart(GtkDrawingArea*, cairo_t* cr, int w, int h, gpointer data) {
    auto* self = static_cast<DashboardPage*>(data);
    if (self->runs_.empty()) return;

    cairo_set_source_rgb(cr, 0.15, 0.15, 0.15);
    cairo_paint(cr);

    double max_score = 0;
    for (auto& r : self->runs_)
        max_score = std::max(max_score, std::max(r.total_score_single, r.total_score_multi));
    if (max_score <= 0) return;

    int n = static_cast<int>(self->runs_.size());
    double step = static_cast<double>(w) / std::max(n - 1, 1);

    // Single-thread line (blue)
    cairo_set_source_rgb(cr, 0.3, 0.6, 1.0);
    cairo_set_line_width(cr, 2.0);
    for (int i = 0; i < n; ++i) {
        double x = (n - 1 - i) * step;
        double y = h - (self->runs_[i].total_score_single / max_score) * (h - 20) - 10;
        if (i == 0) cairo_move_to(cr, x, y);
        else        cairo_line_to(cr, x, y);
    }
    cairo_stroke(cr);

    // Multi-thread line (orange)
    cairo_set_source_rgb(cr, 1.0, 0.6, 0.1);
    for (int i = 0; i < n; ++i) {
        double x = (n - 1 - i) * step;
        double y = h - (self->runs_[i].total_score_multi / max_score) * (h - 20) - 10;
        if (i == 0) cairo_move_to(cr, x, y);
        else        cairo_line_to(cr, x, y);
    }
    cairo_stroke(cr);
}

void DashboardPage::on_delete_btn(GtkButton*, gpointer data) {
    auto* self = static_cast<DashboardPage*>(data);
    GtkListBoxRow* row = gtk_list_box_get_selected_row(GTK_LIST_BOX(self->list_box_));
    if (!row) return;
    int idx = gtk_list_box_row_get_index(row);
    if (idx >= 0 && idx < static_cast<int>(self->runs_.size())) {
        self->db_.delete_run(self->runs_[idx].id);
        self->refresh();
    }
}

void DashboardPage::on_export_btn(GtkButton*, gpointer data) {
    auto* self = static_cast<DashboardPage*>(data);
    GtkListBoxRow* row = gtk_list_box_get_selected_row(GTK_LIST_BOX(self->list_box_));
    if (!row) return;
    int idx = gtk_list_box_row_get_index(row);
    if (idx < 0 || idx >= static_cast<int>(self->runs_.size())) return;

    auto& run = self->runs_[idx];
    json results_arr = json::array();
    for (auto& r : run.results)
        results_arr.push_back({{"compiler", r.compiler}, {"score_single", r.score_single},
                                {"score_multi", r.score_multi}, {"work_units", r.work_units},
                                {"wall_single", r.single.wall_time_sec},
                                {"wall_multi", r.multi.wall_time_sec},
                                {"peak_rss_mb", r.single.peak_rss_mb}});
    json j = {
        {"id",           run.id},
        {"timestamp",    run.timestamp},
        {"score_single", run.total_score_single},
        {"score_multi",  run.total_score_multi},
        {"results",      results_arr}
    };
    std::string path = std::string(g_get_home_dir()) + "/compilebench-run-" +
                       std::to_string(run.id) + ".json";
    std::ofstream f(path);
    if (!f) {
        g_warning("Failed to open export file: %s", path.c_str());
        return;
    }
    f << j.dump(2);

    // GtkMessageDialog is deprecated in GTK 4.10+. Use GtkAlertDialog (GTK 4.10+) if available.
    // For compatibility with GTK 4.0–4.9, use gtk_message_dialog_new with a suppression pragma.
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wdeprecated-declarations"
    auto* dialog = gtk_message_dialog_new(
        GTK_WINDOW(gtk_widget_get_root(self->root_)),
        GTK_DIALOG_MODAL, GTK_MESSAGE_INFO, GTK_BUTTONS_OK,
        "Exported to %s", path.c_str());
#pragma GCC diagnostic pop
    gtk_window_present(GTK_WINDOW(dialog));
    g_signal_connect(dialog, "response", G_CALLBACK(+[](GtkDialog* d, int, gpointer) {
        gtk_window_destroy(GTK_WINDOW(d));
    }), nullptr);
}

}  // namespace ui
