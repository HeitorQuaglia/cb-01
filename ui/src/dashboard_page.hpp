#pragma once
#include <gtk/gtk.h>
#include "db.hpp"
namespace ui {
class DashboardPage {
public:
    explicit DashboardPage(cb::Database& db);
    GtkWidget* widget() const { return root_; }
    void refresh();
private:
    GtkWidget* root_;
    cb::Database& db_;
};
}
