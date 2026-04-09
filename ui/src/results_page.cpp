#include "results_page.hpp"
namespace ui {
ResultsPage::ResultsPage() {
    root_ = gtk_label_new("Results — coming soon");
}
void ResultsPage::show_result(const cb::BenchmarkResult&) {}
}
