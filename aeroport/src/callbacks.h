#include <gtk/gtk.h>


void
on_BIbuttonModifier_clicked            (GtkButton       *button,
                                        gpointer         user_data);

void
on_BIbuttonSupprimer_clicked           (GtkButton       *button,
                                        gpointer         user_data);

void
on_BIbuttonRechercher_clicked          (GtkButton       *button,
                                        gpointer         user_data);

void
on_BIbuttonAfficherTout_clicked        (GtkButton       *button,
                                        gpointer         user_data);

void
on_BItreeviewPersonnel_row_activated   (GtkTreeView     *treeview,
                                        GtkTreePath     *path,
                                        GtkTreeViewColumn *column,
                                        gpointer         user_data);

void
on_BIcomboTri_changed                  (GtkComboBox     *combobox,
                                        gpointer         user_data);

void
on_BIradioCroissant_toggled            (GtkToggleButton *togglebutton,
                                        gpointer         user_data);

void
on_BIradioDecroissant_toggled          (GtkToggleButton *togglebutton,
                                        gpointer         user_data);

void
on_BIbuttonAjouter_clicked             (GtkButton       *button,
                                        gpointer         user_data);

void
on_BIbuttonStatActualiser_clicked      (GtkButton       *button,
                                        gpointer         user_data);
