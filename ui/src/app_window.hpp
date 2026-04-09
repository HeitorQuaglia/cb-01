#pragma once
#include <gtk/gtk.h>
#include <memory>
#include "runner.hpp"
#include "db.hpp"

namespace ui {

class DashboardPage;
class RunPage;
class ResultsPage;

class AppWindow {
public:
    AppWindow(GtkApplication* app, cb::Database& db);
    ~AppWindow();
    GtkWidget* widget() const { return window_; }

private:
    GtkWidget* window_;
    GtkWidget* stack_;
    GtkWidget* switcher_;

    std::unique_ptr<DashboardPage> dashboard_;
    std::unique_ptr<RunPage>       run_page_;
    std::unique_ptr<ResultsPage>   results_page_;

    cb::BenchmarkRunner runner_;
    cb::Database& db_;
};

}  // namespace ui
