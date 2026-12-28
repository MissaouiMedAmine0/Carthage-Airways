
#ifdef HAVE_CONFIG_H
#  include <config.h>
#endif

#include <gtk/gtk.h>

#include "interface.h"
#include "support.h"
#include "callbacks.h"

int
main (int argc, char *argv[])
{
  GtkWidget *AdminAvion;
  GtkWidget *ConsultationAvion;

#ifdef ENABLE_NLS
  bindtextdomain (GETTEXT_PACKAGE, PACKAGE_LOCALE_DIR);
  bind_textdomain_codeset (GETTEXT_PACKAGE, "UTF-8");
  textdomain (GETTEXT_PACKAGE);
#endif

  gtk_set_locale ();
  gtk_init (&argc, &argv);

  add_pixmap_directory (PACKAGE_DATA_DIR "/" PACKAGE "/pixmaps");

  /* Fenetre principale : quitter l'application quand on la ferme */
  AdminAvion = create_AdminAvion ();
  g_signal_connect (AdminAvion, "destroy", G_CALLBACK (gtk_main_quit), NULL);
  initialiser_fenetre_admin (AdminAvion);
  gtk_widget_show (AdminAvion);

  /* Fenetre de consultation */
  ConsultationAvion = create_ConsultationAvion ();
  initialiser_fenetre_consultation (ConsultationAvion);
  gtk_widget_show (ConsultationAvion);

  /* HistoriqueAvion et AvionEnMaintenance s'ouvrent depuis les boutons */

  gtk_main ();
  return 0;
}
