#include "app_window.hpp"
#include "dashboard_page.hpp"
#include "run_page.hpp"
#include "results_page.hpp"

namespace ui {

AppWindow::AppWindow(GtkApplication* app, cb::Database& db) : db_(db) {
    window_   = gtk_application_window_new(app);
    gtk_window_set_title(GTK_WINDOW(window_), "CompileBench");
    gtk_window_set_default_size(GTK_WINDOW(window_), 1024, 700);

    GtkWidget* vbox     = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
    stack_              = gtk_stack_new();
    switcher_           = gtk_stack_switcher_new();
    gtk_stack_switcher_set_stack(GTK_STACK_SWITCHER(switcher_), GTK_STACK(stack_));

    // Create pages
    dashboard_    = std::make_unique<DashboardPage>(db_);
    results_page_ = std::make_unique<ResultsPage>();
    run_page_     = std::make_unique<RunPage>(runner_, [this](cb::BenchmarkResult result) {
        db_.save_run(result);
        dashboard_->refresh();
        results_page_->show_result(result);
        // Switch to results page
        gtk_stack_set_visible_child_name(GTK_STACK(stack_), "results");
    });

    gtk_stack_add_titled(GTK_STACK(stack_), dashboard_->widget(),  "dashboard", "Dashboard");
    gtk_stack_add_titled(GTK_STACK(stack_), run_page_->widget(),   "run",       "Run");
    gtk_stack_add_titled(GTK_STACK(stack_), results_page_->widget(),"results",  "Results");

    gtk_box_append(GTK_BOX(vbox), switcher_);
    gtk_box_append(GTK_BOX(vbox), stack_);
    gtk_widget_set_vexpand(stack_, TRUE);
    gtk_window_set_child(GTK_WINDOW(window_), vbox);
}

AppWindow::~AppWindow() = default;  // unique_ptr members destroy pages in reverse construction order

}  // namespace ui
