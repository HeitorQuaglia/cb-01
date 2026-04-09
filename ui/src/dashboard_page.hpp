#pragma once
#include <gtk/gtk.h>
#include "db.hpp"
#include "benchmark.hpp"
#include <vector>

namespace ui {

class DashboardPage {
public:
    explicit DashboardPage(cb::Database& db);
    GtkWidget* widget() const { return root_; }
    void refresh();  // reload from DB and repaint

private:
    GtkWidget*  root_;
    GtkWidget*  list_box_;        // GtkListBox showing run history rows
    GtkWidget*  drawing_area_;
    GtkWidget*  delete_btn_;
    GtkWidget*  export_btn_;
    cb::Database& db_;
    std::vector<cb::BenchmarkResult> runs_;

    void build_column_view();
    void build_chart();
    void on_delete_clicked();
    void on_export_clicked();

    static void draw_chart(GtkDrawingArea*, cairo_t*, int, int, gpointer);
    static void on_delete_btn(GtkButton*, gpointer);
    static void on_export_btn(GtkButton*, gpointer);
};

}  // namespace ui
