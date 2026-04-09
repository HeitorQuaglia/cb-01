#include <gtk/gtk.h>
#include <filesystem>
#include "app_window.hpp"
#include "db.hpp"

static void activate(GtkApplication* app, gpointer) {
    std::string db_path = std::string(g_get_user_data_dir()) + "/compilebench/history.db";
    auto* db = new cb::Database(db_path);
    db->open();

    auto* win = new ui::AppWindow(app, *db);
    gtk_widget_set_visible(win->widget(), TRUE);
}

int main(int argc, char** argv) {
    auto* app = gtk_application_new("io.github.compilebench", G_APPLICATION_DEFAULT_FLAGS);
    g_signal_connect(app, "activate", G_CALLBACK(activate), nullptr);
    int status = g_application_run(G_APPLICATION(app), argc, argv);
    g_object_unref(app);
    return status;
}
