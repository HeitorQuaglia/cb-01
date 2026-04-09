#pragma once
#include <gtk/gtk.h>
#include "runner.hpp"
#include "db.hpp"

namespace ui {

class DashboardPage;
class RunPage;
class ResultsPage;

class AppWindow {
public:
    AppWindow(GtkApplication* app, cb::Database& db);
    GtkWidget* widget() const { return window_; }

private:
    GtkWidget* window_;
    GtkWidget* stack_;
    GtkWidget* switcher_;

    DashboardPage* dashboard_;
    RunPage*       run_page_;
    ResultsPage*   results_page_;

    cb::BenchmarkRunner runner_;
    cb::Database& db_;

    static void on_activate(GtkApplication* app, gpointer data);
};

}  // namespace ui
