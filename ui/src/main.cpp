#include <gtk/gtk.h>
#include <filesystem>
#include "app_window.hpp"
#include "db.hpp"

static void activate(GtkApplication* app, gpointer) {
    // Database and AppWindow are heap-allocated and freed when the window is destroyed.
    std::string db_path = std::string(g_get_user_data_dir()) + "/compilebench/history.db";
    auto* db = new cb::Database(db_path);
    db->open();

    auto* win = new ui::AppWindow(app, *db);
    // Free C++ wrappers when the GTK window widget is destroyed (e.g. on window close).
    struct Ptrs { ui::AppWindow* win; cb::Database* db; };
    auto* ptrs = new Ptrs{win, db};
    g_signal_connect(win->widget(), "destroy", G_CALLBACK(+[](GtkWidget*, gpointer data) {
        auto* p = static_cast<Ptrs*>(data);
        delete p->win;
        delete p->db;
        delete p;
    }), ptrs);
    gtk_widget_set_visible(win->widget(), TRUE);
}

int main(int argc, char** argv) {
    auto* app = gtk_application_new("io.github.compilebench", G_APPLICATION_DEFAULT_FLAGS);
    g_signal_connect(app, "activate", G_CALLBACK(activate), nullptr);
    int status = g_application_run(G_APPLICATION(app), argc, argv);
    g_object_unref(app);
    return status;
}
