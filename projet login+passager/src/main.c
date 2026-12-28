#ifdef HAVE_CONFIG_H
#  include <config.h>
#endif

#include <gtk/gtk.h>

#include "interface.h"
#include "support.h"

int main(int argc, char *argv[])
{
    GtkWidget *login;

    gtk_set_locale();
    gtk_init(&argc, &argv);
    add_pixmap_directory("pixmaps");

    login = create_Login();
    g_signal_connect(login, "destroy", G_CALLBACK(gtk_main_quit), NULL);
    gtk_widget_show(login);

    gtk_main();
    return 0;
}
