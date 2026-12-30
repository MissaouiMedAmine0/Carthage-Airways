#include <gtk/gtk.h>
#include "navigation.h"
#include "interface.h"
#include "support.h"
#include "gestion_avions.h"
#include "fond.h"

static void
revenir (GtkWidget *fenetre, gpointer menu)
{
  gtk_widget_show (GTK_WIDGET (menu));
}

static void
ouvrir_vols_admin (GtkButton *b, gpointer menu)
{
  vols_ouvrir (GTK_WIDGET (menu), 1);
}

static void
ouvrir_vols_consultation (GtkButton *b, gpointer menu)
{
  vols_ouvrir (GTK_WIDGET (menu), 0);
}

static void
ouvrir_avions_admin (GtkButton *b, gpointer menu)
{
  GtkWidget *f = fond_appliquer (create_AdminAvion ());

  initialiser_fenetre_admin (f);
  g_signal_connect (f, "destroy", G_CALLBACK (revenir), menu);
  gtk_widget_show (f);
  gtk_widget_hide (GTK_WIDGET (menu));
}

static void
ouvrir_avions_consultation (GtkButton *b, gpointer menu)
{
  GtkWidget *f = fond_appliquer (create_ConsultationAvion ());

  initialiser_fenetre_consultation (f);
  g_signal_connect (f, "destroy", G_CALLBACK (revenir), menu);
  gtk_widget_show (f);
  gtk_widget_hide (GTK_WIDGET (menu));
}

static void
relier (GtkWidget *menu, const char *bouton, GCallback action)
{
  g_signal_connect (lookup_widget (menu, bouton), "clicked", action, menu);
}

/* bouton d'un module pas encore developpe : grise */
static void
griser (GtkWidget *menu, const char *bouton)
{
  gtk_widget_set_sensitive (lookup_widget (menu, bouton), FALSE);
}

GtkWidget *
menu_admin (void)
{
  GtkWidget *m = fond_appliquer (create_windowAdmin ());

  relier (m, "button2", G_CALLBACK (ouvrir_vols_admin));
  relier (m, "button5", G_CALLBACK (ouvrir_avions_admin));
  griser (m, "button3");
  griser (m, "button4");
  return m;
}

GtkWidget *
menu_passager (void)
{
  GtkWidget *m = fond_appliquer (create_windowPassager ());

  relier (m, "button8", G_CALLBACK (ouvrir_vols_consultation));
  griser (m, "button7");
  griser (m, "button9");
  return m;
}

GtkWidget *
menu_personnel (void)
{
  GtkWidget *m = fond_appliquer (create_windowPersonnel ());

  relier (m, "button1", G_CALLBACK (ouvrir_vols_consultation));
  relier (m, "button2", G_CALLBACK (ouvrir_avions_consultation));
  griser (m, "button3");
  griser (m, "button4");
  griser (m, "button5");
  return m;
}
