#include <gtk/gtk.h>



void
avions_on_btnVerifierMaintenance_clicked      (GtkButton       *button,
                                        gpointer         user_data);

void
avions_on_btnFinMaintenance_clicked           (GtkButton       *button,
                                        gpointer         user_data);

void
avions_on_btnRechercherDispo_clicked          (GtkButton       *button,
                                        gpointer         user_data);

void
avions_on_btnSelectionnerAvion_clicked        (GtkButton       *button,
                                        gpointer         user_data);

void
avions_on_btnRechercher_clicked               (GtkButton       *button,
                                        gpointer         user_data);

void
avions_on_checkFiltreDisponibles_toggled      (GtkToggleButton *togglebutton,
                                        gpointer         user_data);

void
avions_on_btnFiltrer_clicked                  (GtkButton       *button,
                                        gpointer         user_data);

void
avions_on_btnAjouter_clicked                  (GtkButton       *button,
                                        gpointer         user_data);

void
avions_on_btnModifier_clicked                 (GtkButton       *button,
                                        gpointer         user_data);

void
avions_on_btnSupprimer_clicked                (GtkButton       *button,
                                        gpointer         user_data);

void
avions_on_btnAfficher_clicked                 (GtkButton       *button,
                                        gpointer         user_data);

void
avions_on_btnVider_clicked                    (GtkButton       *button,
                                        gpointer         user_data);

void
avions_on_btnHistorique_clicked               (GtkButton       *button,
                                        gpointer         user_data);

void
avions_on_btnRetourAdmin_clicked              (GtkButton       *button,
                                        gpointer         user_data);

void
avions_on_btnAjouterInter_clicked             (GtkButton       *button,
                                        gpointer         user_data);

void
avions_on_btnSupprimerInter_clicked           (GtkButton       *button,
                                        gpointer         user_data);

void
avions_on_btnActualiserHistorique_clicked     (GtkButton       *button,
                                        gpointer         user_data);

void
avions_on_btnFermerHistorique_clicked         (GtkButton       *button,
                                        gpointer         user_data);

void
avions_on_btnOkMaintenance_clicked            (GtkButton       *button,
                                        gpointer         user_data);

void
avions_on_btnRechercherPN_clicked             (GtkButton       *button,
                                        gpointer         user_data);

void
avions_on_btnAfficherDetailsPN_clicked        (GtkButton       *button,
                                        gpointer         user_data);

void
avions_on_btnFermerPN_clicked                 (GtkButton       *button,
                                        gpointer         user_data);

void initialiser_fenetre_admin (GtkWidget *fenetre);
void initialiser_fenetre_consultation (GtkWidget *fenetre);
