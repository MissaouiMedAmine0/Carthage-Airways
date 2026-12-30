#include "fond.h"

static GdkPixbuf *source;

static void
peindre (GtkWidget *w, GdkRegion *zone, const GdkRectangle *limite)
{
  GdkPixbuf *p;
  cairo_t *cr;

  p = gdk_pixbuf_scale_simple (source, w->allocation.width,
                               w->allocation.height, GDK_INTERP_BILINEAR);
  cr = gdk_cairo_create (w->window);
  gdk_cairo_region (cr, zone);
  cairo_clip (cr);
  if (limite != NULL)
    {
      cairo_rectangle (cr, limite->x, limite->y, limite->width, limite->height);
      cairo_clip (cr);
    }
  gdk_cairo_set_source_pixbuf (cr, p, 0, 0);
  cairo_paint (cr);
  if (g_object_get_data (G_OBJECT (w), "voile") != NULL)
    {
      cairo_set_source_rgba (cr, 1, 1, 1, 0.72);   /* lisibilite du texte */
      cairo_paint (cr);
    }
  cairo_destroy (cr);
  g_object_unref (p);
}

static gboolean
dessiner_fond (GtkWidget *w, GdkEventExpose *e, gpointer data)
{
  peindre (w, e->region, NULL);
  return FALSE;   /* GTK dessine ensuite les widgets par-dessus */
}

static gboolean
dessiner_page (GtkWidget *onglets, GdkEventExpose *e, gpointer data)
{
  GtkNotebook *n = GTK_NOTEBOOK (onglets);
  GtkWidget *page = gtk_notebook_get_nth_page (n, gtk_notebook_get_current_page (n));
  GtkWidget *fenetre = gtk_widget_get_toplevel (onglets);

  if (page != NULL && source != NULL && e->window == fenetre->window)
    {
      peindre (fenetre, e->region, &page->allocation);
      gtk_container_propagate_expose (GTK_CONTAINER (onglets), page, e);
    }
  return FALSE;
}

/* parcourt la fenetre : masque les images posees par Glade et traite les onglets */
static void
preparer (GtkWidget *w, gpointer data)
{
  if (GTK_IS_IMAGE (w) && GTK_IS_FIXED (gtk_widget_get_parent (w)))
    gtk_widget_hide (w);
  if (GTK_IS_NOTEBOOK (w))
    g_signal_connect_after (w, "expose-event", G_CALLBACK (dessiner_page), NULL);
  if (GTK_IS_CONTAINER (w))
    gtk_container_foreach (GTK_CONTAINER (w), preparer, NULL);
}

GtkWidget *
fond_appliquer (GtkWidget *fenetre)
{
  if (source == NULL)
    source = gdk_pixbuf_new_from_file ("pixmaps/fond.png", NULL);
  if (source == NULL)
    {
      g_warning ("fond.png introuvable");
      return fenetre;
    }
  preparer (fenetre, NULL);
  gtk_widget_set_app_paintable (fenetre, TRUE);
  g_signal_connect (fenetre, "expose-event", G_CALLBACK (dessiner_fond), NULL);
  return fenetre;
}
