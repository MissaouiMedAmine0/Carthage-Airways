#include <gtk/gtk.h>



void
vols_on_btn_admin_clicked                   (GtkButton       *button,
                                        gpointer         user_data);

void
vols_on_btn_passager_clicked                (GtkButton       *button,
                                        gpointer         user_data);

void
vols_on_btn_retour_admin_clicked            (GtkButton       *button,
                                        gpointer         user_data);

void
vols_on_btn_rechercher_admin_clicked        (GtkButton       *button,
                                        gpointer         user_data);

void
vols_on_btn_filtrer_clicked                 (GtkButton       *button,
                                        gpointer         user_data);

void
vols_on_btn_actualiser_clicked              (GtkButton       *button,
                                        gpointer         user_data);

void
vols_on_btn_ajouter_clicked                 (GtkButton       *button,
                                        gpointer         user_data);

void
vols_on_btn_modifier_clicked                (GtkButton       *button,
                                        gpointer         user_data);

void
vols_on_btn_supprimer_clicked               (GtkButton       *button,
                                        gpointer         user_data);

void
vols_on_btn_reinitialiser_clicked           (GtkButton       *button,
                                        gpointer         user_data);

void
vols_on_btn_calculer_duree_clicked          (GtkButton       *button,
                                        gpointer         user_data);

void
vols_on_btn_details_admin_clicked           (GtkButton       *button,
                                        gpointer         user_data);

void
vols_on_tree_admin_cursor_changed           (GtkTreeView     *treeview,
                                        gpointer         user_data);

void
vols_on_btn_affecter_avion_clicked          (GtkButton       *button,
                                        gpointer         user_data);

void
vols_on_btn_verifier_coherence_clicked      (GtkButton       *button,
                                        gpointer         user_data);

void
vols_on_btn_annuler_cascade_clicked         (GtkButton       *button,
                                        gpointer         user_data);

void
vols_on_btn_liberer_avion_clicked           (GtkButton       *button,
                                        gpointer         user_data);

void
vols_on_btn_liberer_equipage_clicked        (GtkButton       *button,
                                        gpointer         user_data);

void
vols_on_btn_exporter_clicked                (GtkButton       *button,
                                        gpointer         user_data);

void
vols_on_btn_retour_passager_clicked         (GtkButton       *button,
                                        gpointer         user_data);

void
vols_on_btn_rechercher_passager_clicked     (GtkButton       *button,
                                        gpointer         user_data);

void
vols_on_btn_effacer_recherche_clicked       (GtkButton       *button,
                                        gpointer         user_data);

void
vols_on_btn_details_passager_clicked        (GtkButton       *button,
                                        gpointer         user_data);

void
vols_on_btn_actualiser_passager_clicked     (GtkButton       *button,
                                        gpointer         user_data);

/* Prépare les fenêtres (colonnes, libellés, comptes, navigation). */
void
init_application                       (GtkWidget       *accueil,
                                        GtkWidget       *admin,
                                        GtkWidget       *passager);
