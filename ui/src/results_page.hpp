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
};
}
