#include <gtk/gtk.h>


void
on_btnVerifierMaintenance_clicked      (GtkButton       *button,
                                        gpointer         user_data);

void
on_btnFinMaintenance_clicked           (GtkButton       *button,
                                        gpointer         user_data);

void
on_btnRechercherDispo_clicked          (GtkButton       *button,
                                        gpointer         user_data);

void
on_btnSelectionnerAvion_clicked        (GtkButton       *button,
                                        gpointer         user_data);

void
on_btnRechercher_clicked               (GtkButton       *button,
                                        gpointer         user_data);

void
on_checkFiltreDisponibles_toggled      (GtkToggleButton *togglebutton,
                                        gpointer         user_data);

void
on_btnFiltrer_clicked                  (GtkButton       *button,
                                        gpointer         user_data);

void
on_btnAjouter_clicked                  (GtkButton       *button,
                                        gpointer         user_data);

void
on_btnModifier_clicked                 (GtkButton       *button,
                                        gpointer         user_data);

void
on_btnSupprimer_clicked                (GtkButton       *button,
                                        gpointer         user_data);

void
on_btnAfficher_clicked                 (GtkButton       *button,
                                        gpointer         user_data);

void
on_btnVider_clicked                    (GtkButton       *button,
                                        gpointer         user_data);

void
on_btnHistorique_clicked               (GtkButton       *button,
                                        gpointer         user_data);

void
on_btnRetourAdmin_clicked              (GtkButton       *button,
                                        gpointer         user_data);

void
on_btnAjouterInter_clicked             (GtkButton       *button,
                                        gpointer         user_data);

void
on_btnSupprimerInter_clicked           (GtkButton       *button,
                                        gpointer         user_data);

void
on_btnActualiserHistorique_clicked     (GtkButton       *button,
                                        gpointer         user_data);

void
on_btnFermerHistorique_clicked         (GtkButton       *button,
                                        gpointer         user_data);

void
on_btnOkMaintenance_clicked            (GtkButton       *button,
                                        gpointer         user_data);

void
on_btnRechercherPN_clicked             (GtkButton       *button,
                                        gpointer         user_data);

void
on_btnAfficherDetailsPN_clicked        (GtkButton       *button,
                                        gpointer         user_data);

void
on_btnFermerPN_clicked                 (GtkButton       *button,
                                        gpointer         user_data);

void initialiser_fenetre_admin (GtkWidget *fenetre);
void initialiser_fenetre_consultation (GtkWidget *fenetre);
