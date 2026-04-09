#pragma once
#include <gtk/gtk.h>
#include "runner.hpp"
namespace ui {
class RunPage {
public:
    RunPage(cb::BenchmarkRunner& runner,
            std::function<void(cb::BenchmarkResult)> on_complete);
    GtkWidget* widget() const { return root_; }
private:
    GtkWidget* root_;
};
}
