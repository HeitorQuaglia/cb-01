#include "run_page.hpp"
namespace ui {
RunPage::RunPage(cb::BenchmarkRunner& runner,
                 std::function<void(cb::BenchmarkResult)> on_complete) {
    root_ = gtk_label_new("Run page — coming soon");
}
}
