#include <gtk/gtk.h>
#include <glib/gstdio.h>
#include "interface.h"
#include "support.h"
#include "fond.h"

int main (int argc, char *argv[])
{
  GtkWidget *login;
  char *exe, *dossier;

  gtk_set_locale ();
  gtk_init (&argc, &argv);

  /* les .txt et pixmaps/ sont dans le dossier du projet */
  exe = g_file_read_link ("/proc/self/exe", NULL);
  if (exe)
    {
      char *src = g_path_get_dirname (exe);   /* .../projet/src */
      dossier = g_path_get_dirname (src);
      g_free (src);
      if (g_chdir (dossier) != 0)
        g_warning ("dossier inaccessible");
      g_free (dossier);
      g_free (exe);
    }

  add_pixmap_directory ("pixmaps");
  login = fond_appliquer (create_Login ());
  gtk_widget_set_size_request (login, 1050, 700);
  g_signal_connect (login, "destroy", G_CALLBACK (gtk_main_quit), NULL);
  gtk_widget_show (login);
  gtk_main ();
  return 0;
}
