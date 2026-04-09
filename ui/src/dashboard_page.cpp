#include "dashboard_page.hpp"
namespace ui {
DashboardPage::DashboardPage(cb::Database& db) : db_(db) {
    root_ = gtk_label_new("Dashboard — coming soon");
}
void DashboardPage::refresh() {}
}
