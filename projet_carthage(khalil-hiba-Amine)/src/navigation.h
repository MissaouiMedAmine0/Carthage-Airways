#ifndef NAVIGATION_H
#define NAVIGATION_H
#include <gtk/gtk.h>

/* Menus d'accueil de chaque role, avec les boutons relies aux modules. */
GtkWidget *menu_admin (void);
GtkWidget *menu_passager (void);
GtkWidget *menu_personnel (void);

/* Defini dans callbacks_vols.c */
void vols_ouvrir (GtkWidget *menu, int admin);

#endif
