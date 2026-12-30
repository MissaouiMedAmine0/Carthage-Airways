#ifdef HAVE_CONFIG_H
#  include <config.h>
#endif

#include <stdio.h>
#include <string.h>
#include <gtk/gtk.h>

#include "callbacks.h"
#include "interface.h"
#include "support.h"
#include "passager.h"
#include "auth.h"
#include "navigation.h"
#include "fond.h"
#include "gestion_vols.h"
#include "gestion_avions.h"

#define FICHIER "passager.txt"

/* ---------- outils ---------- */

static GtkWidget *W(GtkWidget *w, const char *nom)
{
    return lookup_widget(w, nom);
}

static void message(const char *texte)
{
    GtkWidget *d = gtk_message_dialog_new(NULL, GTK_DIALOG_MODAL,
        GTK_MESSAGE_INFO, GTK_BUTTONS_OK, "%s", texte);
    gtk_dialog_run(GTK_DIALOG(d));
    gtk_widget_destroy(d);
}

static void changer_fenetre(GtkWidget *w, GtkWidget *nouvelle)
{
    gtk_widget_show(nouvelle);
    gtk_widget_hide(gtk_widget_get_toplevel(w));
}

/* le fichier est lu avec %s : les espaces sont stockes sous la forme _ */
static void lire_champ(GtkWidget *w, const char *nom, char *dest, int taille)
{
    g_strlcpy(dest, gtk_entry_get_text(GTK_ENTRY(W(w, nom))), taille);
    g_strstrip(dest);
    g_strdelimit(dest, " \t", '_');
}

static void ecrire_champ(GtkWidget *w, const char *nom, const char *valeur)
{
    char tmp[120];
    g_strlcpy(tmp, valeur, sizeof(tmp));
    g_strdelimit(tmp, "_", ' ');
    gtk_entry_set_text(GTK_ENTRY(W(w, nom)), tmp);
}

static int lire_id(GtkWidget *w, char *id)
{
    lire_champ(w, "entryId", id, 20);
    if (id[0] == '\0')
        message("Saisissez ou sélectionnez un ID.");
    return id[0] != '\0';
}

/* ---------- formulaire <-> structure ---------- */

static int lire_formulaire(GtkWidget *w, passager *p)
{
    gchar *nat;

    lire_champ(w, "entryId", p->id, sizeof(p->id));
    lire_champ(w, "entryNom", p->nom, sizeof(p->nom));
    lire_champ(w, "entryPrenom", p->prenom, sizeof(p->prenom));
    lire_champ(w, "entryEmail", p->email, sizeof(p->email));
    lire_champ(w, "entryTel", p->telephone, sizeof(p->telephone));
    lire_champ(w, "entryAdresse", p->adresse, sizeof(p->adresse));

    p->ddn.j = gtk_spin_button_get_value_as_int(GTK_SPIN_BUTTON(W(w, "spinJour")));
    p->ddn.m = gtk_spin_button_get_value_as_int(GTK_SPIN_BUTTON(W(w, "spinMois")));
    p->ddn.a = gtk_spin_button_get_value_as_int(GTK_SPIN_BUTTON(W(w, "spinAnnee")));

    strcpy(p->sexe, gtk_toggle_button_get_active(
        GTK_TOGGLE_BUTTON(W(w, "radioHomme"))) ? "Homme" : "Femme");

    nat = gtk_combo_box_get_active_text(GTK_COMBO_BOX(W(w, "comboNationalite")));

    if (!p->id[0] || !p->nom[0] || !p->prenom[0] || !p->email[0]
        || !p->telephone[0] || !p->adresse[0] || nat == NULL)
    {
        message("Veuillez remplir tous les champs.");
        g_free(nat);
        return 0;
    }
    g_strlcpy(p->nationalite, nat, sizeof(p->nationalite));
    g_free(nat);
    return 1;
}

static void afficher_fidelite(GtkWidget *w, int points, const char *niveau)
{
    char texte[20];
    int remise = points >= 600 ? 15 : points >= 300 ? 10 : points >= 100 ? 5 : 0;

    sprintf(texte, "%d", points);
    gtk_label_set_text(GTK_LABEL(W(w, "XYlabelSoldePoints")), texte);
    gtk_label_set_text(GTK_LABEL(W(w, "XYlabelNiveau")), niveau);
    sprintf(texte, "%d %%", remise);
    gtk_label_set_text(GTK_LABEL(W(w, "XYlabelRemise")), texte);
}

static void remplir_formulaire(GtkWidget *w, passager p)
{
    GtkComboBox *combo = GTK_COMBO_BOX(W(w, "comboNationalite"));
    GtkTreeModel *m = gtk_combo_box_get_model(combo);
    GtkTreeIter it;
    gboolean ok;

    ecrire_champ(w, "entryId", p.id);
    ecrire_champ(w, "entryNom", p.nom);
    ecrire_champ(w, "entryPrenom", p.prenom);
    ecrire_champ(w, "entryEmail", p.email);
    ecrire_champ(w, "entryTel", p.telephone);
    ecrire_champ(w, "entryAdresse", p.adresse);
    gtk_spin_button_set_value(GTK_SPIN_BUTTON(W(w, "spinJour")), p.ddn.j);
    gtk_spin_button_set_value(GTK_SPIN_BUTTON(W(w, "spinMois")), p.ddn.m);
    gtk_spin_button_set_value(GTK_SPIN_BUTTON(W(w, "spinAnnee")), p.ddn.a);
    gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(W(w,
        g_ascii_strcasecmp(p.sexe, "Homme") == 0 ? "radioHomme" : "radioFemme")), TRUE);

    gtk_combo_box_set_active(combo, -1);
    for (ok = gtk_tree_model_get_iter_first(m, &it); ok;
         ok = gtk_tree_model_iter_next(m, &it))
    {
        gchar *s;
        gtk_tree_model_get(m, &it, 0, &s, -1);
        if (g_ascii_strcasecmp(s, p.nationalite) == 0)
            gtk_combo_box_set_active_iter(combo, &it);
        g_free(s);
    }

    gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(W(w, "checkBloque")), p.compte_bloque);
    ecrire_champ(w, "entryMotif", p.compte_bloque ? p.motif_blocage : "");
    afficher_fidelite(w, p.points, p.niveau);
}

/* ---------- listes (TreeView) ---------- */

static GtkListStore *preparer_liste(GtkWidget *vue, int n, const char **titres)
{
    GtkListStore *s;
    int i;

    if (gtk_tree_view_get_model(GTK_TREE_VIEW(vue)) == NULL)
    {
        GType types[6];
        for (i = 0; i < n; i++)
        {
            types[i] = G_TYPE_STRING;
            gtk_tree_view_insert_column_with_attributes(GTK_TREE_VIEW(vue), -1,
                titres[i], gtk_cell_renderer_text_new(), "text", i, NULL);
        }
        s = gtk_list_store_newv(n, types);
        gtk_tree_view_set_model(GTK_TREE_VIEW(vue), GTK_TREE_MODEL(s));
        g_object_unref(s);
    }
    s = GTK_LIST_STORE(gtk_tree_view_get_model(GTK_TREE_VIEW(vue)));
    gtk_list_store_clear(s);
    return s;
}

static void actualiser_liste(GtkWidget *w)
{
    const char *titres[] = {"ID", "Nom", "Prénom", "Email", "Niveau", "Bloqué"};
    GtkListStore *s = preparer_liste(W(w, "treeviewPassagers"), 6, titres);
    int bloques = gtk_toggle_button_get_active(
        GTK_TOGGLE_BUTTON(W(w, "checkFiltreBloques")));
    FILE *f = fopen(FICHIER, "r");
    passager p;
    GtkTreeIter it;

    if (f == NULL)
        return;
    while (fscanf(f, "%19s %29s %29s %d %d %d %9s %29s %49s %19s %99s %d %d %d %99s %d %19s %d %d",
                  p.id, p.nom, p.prenom, &p.ddn.j, &p.ddn.m, &p.ddn.a,
                  p.sexe, p.nationalite, p.email, p.telephone, p.adresse,
                  &p.assistance_pmr, &p.newsletter, &p.compte_bloque,
                  p.motif_blocage, &p.points, p.niveau,
                  &p.nb_reservations, &p.nb_vols) == 19)
    {
        if (bloques && !p.compte_bloque)
            continue;
        gtk_list_store_append(s, &it);
        gtk_list_store_set(s, &it, 0, p.id, 1, p.nom, 2, p.prenom, 3, p.email,
                           4, p.niveau, 5, p.compte_bloque ? "Oui" : "Non", -1);
    }
    fclose(f);
}

/* clic sur une ligne : on charge le passager dans le formulaire */
static void on_selection(GtkTreeSelection *sel, gpointer fenetre)
{
    GtkTreeModel *m;
    GtkTreeIter it;
    gchar *id;
    passager p;

    if (!gtk_tree_selection_get_selected(sel, &m, &it))
        return;
    gtk_tree_model_get(m, &it, 0, &id, -1);
    p = chercher(FICHIER, id);
    if (p.id[0])
        remplir_formulaire(GTK_WIDGET(fenetre), p);
    g_free(id);
}

/* ---------- login et navigation ---------- */

void on_XYbtnConnexion_clicked(GtkWidget *w, gpointer user_data)
{
    const char *login = gtk_entry_get_text(GTK_ENTRY(W(w, "entryLogin")));
    const char *mdp = gtk_entry_get_text(GTK_ENTRY(W(w, "entryMotDePasse")));
    char role[20], id[20];
    passager p;

    if (gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(W(w, "radioAdmin"))))
    {
        if (!authentifier("utilisateurs.txt", login, mdp, role))
            message("Login ou mot de passe incorrect.");
        else if (strcmp(role, "admin") == 0)
            changer_fenetre(w, menu_admin());
        else
            changer_fenetre(w, menu_personnel());
        return;
    }

    /* passager : login = ID, mot de passe = telephone */
    g_strlcpy(id, login, sizeof(id));
    p = chercher(FICHIER, id);
    if (!p.id[0] || strcmp(p.telephone, mdp) != 0)
        message("Login ou mot de passe incorrect.");
    else if (verifier_acces(FICHIER, id) == 0)
        gtk_widget_show(fond_appliquer (create_CompteBloque ()));
    else
        changer_fenetre(w, menu_passager());
}

void on_XYcheckAfficherMdp_toggled(GtkWidget *w, gpointer user_data)
{
    gtk_entry_set_visibility(GTK_ENTRY(W(w, "entryMotDePasse")),
        gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(w)));
}

void on_XYbtnQuitterLogin_clicked(GtkWidget *w, gpointer u) { gtk_main_quit(); }
void on_btnQuitter_clicked(GtkWidget *w, gpointer u)        { gtk_main_quit(); }
void on_windowAdmin_destroy(GtkWidget *w, gpointer u)       { gtk_main_quit(); }
void on_windowPassager_destroy(GtkWidget *w, gpointer u)    { gtk_main_quit(); }
void on_windowPersonnel_destroy(GtkWidget *w, gpointer u)   { gtk_main_quit(); }

void on_btnDeconnexion_clicked(GtkWidget *w, gpointer u)
{
    changer_fenetre(w, fond_appliquer (create_Login ()));
}

static gboolean retour_menu_passagers(GtkWidget *f, GdkEvent *e, gpointer u)
{
    gtk_widget_show(menu_admin());
    gtk_widget_destroy(f);
    return TRUE;
}

void on_button1_clicked(GtkWidget *w, gpointer u)
{
    GtkWidget *f = fond_appliquer (create_AdminPassager ());
    g_signal_connect(gtk_tree_view_get_selection(GTK_TREE_VIEW(W(f, "treeviewPassagers"))),
                     "changed", G_CALLBACK(on_selection), f);
    g_signal_connect(f, "delete-event", G_CALLBACK(retour_menu_passagers), NULL);
    actualiser_liste(f);
    changer_fenetre(w, f);
}

void on_XYbtnRetourAdmin_clicked(GtkWidget *w, gpointer u)
{
    changer_fenetre(w, menu_admin());
}

/* ---------- gestion des passagers ---------- */

void on_XYbtnAjouter_clicked(GtkWidget *w, gpointer u)
{
    passager p;
    memset(&p, 0, sizeof(p));
    if (!lire_formulaire(w, &p))
        return;
    strcpy(p.motif_blocage, "aucun");
    strcpy(p.niveau, "Standard");
    message(ajouter(FICHIER, p) == 1 ? "Passager ajouté."
                                     : "Ajout impossible : cet ID existe déjà ?");
    actualiser_liste(w);
}

void on_XYbtnModifier_clicked(GtkWidget *w, gpointer u)
{
    char id[20];
    passager p;
    if (!lire_id(w, id))
        return;
    p = chercher(FICHIER, id);   /* on garde points, blocage, vols... */
    if (!p.id[0])
    {
        message("Passager introuvable.");
        return;
    }
    if (!lire_formulaire(w, &p))
        return;
    message(modifier(FICHIER, id, p) == 1 ? "Passager modifié." : "Échec.");
    actualiser_liste(w);
}

void on_XYbtnSupprimer_clicked(GtkWidget *w, gpointer u)
{
    char id[20];
    if (!lire_id(w, id))
        return;
    message(supprimer(FICHIER, id) == 1 ? "Passager supprimé." : "Passager introuvable.");
    actualiser_liste(w);
}

void on_XYbtnRechercher_clicked(GtkWidget *w, gpointer u)
{
    char id[20];
    passager p;
    lire_champ(w, "entryRecherche", id, sizeof(id));
    p = chercher(FICHIER, id);
    if (p.id[0])
        remplir_formulaire(w, p);
    else
        message("Passager introuvable.");
}

void on_XYbtnAfficher_clicked(GtkWidget *w, gpointer u)           { actualiser_liste(w); }
void on_XYcheckFiltreBloques_toggled(GtkWidget *w, gpointer u)    { actualiser_liste(w); }

void on_XYbtnTrier_clicked(GtkWidget *w, gpointer u)
{
    if (gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(W(w, "radioTriCroissant"))))
        trier_croissant(FICHIER);
    else
        trier_decroissant(FICHIER);
    actualiser_liste(w);
}

void on_XYbtnVider_clicked(GtkWidget *w, gpointer u)
{
    const char *champs[] = {"entryId", "entryNom", "entryPrenom", "entryEmail",
                            "entryTel", "entryAdresse", "entryMotif", "entryRecherche"};
    int i;
    for (i = 0; i < 8; i++)
        ecrire_champ(w, champs[i], "");
    gtk_combo_box_set_active(GTK_COMBO_BOX(W(w, "comboNationalite")), -1);
    gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(W(w, "checkBloque")), FALSE);
    afficher_fidelite(w, 0, "Standard");
}

void on_XYbtnBloquer_clicked(GtkWidget *w, gpointer u)
{
    char id[20], motif[100];
    if (!lire_id(w, id))
        return;
    lire_champ(w, "entryMotif", motif, sizeof(motif));
    if (!motif[0])
        message("Saisissez le motif du blocage.");
    else if (bloquer_compte(FICHIER, id, motif) == 1)
    {
        remplir_formulaire(w, chercher(FICHIER, id));
        actualiser_liste(w);
    }
    else
        message("Passager introuvable.");
}

void on_XYbtnReactiver_clicked(GtkWidget *w, gpointer u)
{
    char id[20];
    if (!lire_id(w, id))
        return;
    if (reactiver_compte(FICHIER, id) == 1)
    {
        remplir_formulaire(w, chercher(FICHIER, id));
        actualiser_liste(w);
    }
    else
        message("Passager introuvable.");
}

/* ---------- statistiques ---------- */

/* lit un fichier resultat "cle;nom prenom;valeur" dans un TreeView */
static void charger_resultat(GtkWidget *vue, const char *fichier, const char **titres)
{
    GtkListStore *s = preparer_liste(vue, 3, titres);
    FILE *f = fopen(fichier, "r");
    char a[40], b[70], c[20];
    GtkTreeIter it;

    if (f == NULL)
        return;
    while (fscanf(f, " %39[^;];%69[^;];%19[^\n]", a, b, c) == 3)
    {
        gtk_list_store_append(s, &it);
        gtk_list_store_set(s, &it, 0, a, 1, b, 2, c, -1);
    }
    fclose(f);
}

static void classer(GtkWidget *w)
{
    const char *t[] = {"Rang", "Passager", "Total"};
    int critere = gtk_toggle_button_get_active(
        GTK_TOGGLE_BUTTON(W(w, "radioClassVols"))) ? 4 : 3;
    int top = gtk_spin_button_get_value_as_int(GTK_SPIN_BUTTON(W(w, "spinTop")));

    classement_passagers(FICHIER, "classement.txt", critere, top);
    charger_resultat(W(w, "treeviewClassement"), "classement.txt", t);
}

static void actualiser_stats(GtkWidget *w)
{
    const char *age[] = {"Tranche d'âge", "Passager", "Âge"};
    const char *fid[] = {"Niveau", "Passager", "Points"};

    statistiques_age(FICHIER, "stat_age.txt");
    charger_resultat(W(w, "treeviewStatAge"), "stat_age.txt", age);
    statistiques_fidelite(FICHIER, "stat_fidelite.txt");
    charger_resultat(W(w, "XYtreeviewStatNiveau"), "stat_fidelite.txt", fid);
    classer(w);
}

void on_XYbtnStatistiques_clicked(GtkWidget *w, gpointer u)
{
    GtkWidget *f = fond_appliquer (create_StatsPassagers ());
    actualiser_stats(f);
    gtk_widget_show(f);
}

void on_XYbtnClasser_clicked(GtkWidget *w, gpointer u)          { classer(w); }
void on_XYbtnActualiserStats_clicked(GtkWidget *w, gpointer u)  { actualiser_stats(w); }

void on_XYbtnFermerStats_clicked(GtkWidget *w, gpointer u)
{
    gtk_widget_destroy(gtk_widget_get_toplevel(w));
}

void on_XYbtnOkBloque_clicked(GtkWidget *w, gpointer u)
{
    gtk_widget_destroy(gtk_widget_get_toplevel(w));
}

/* ---------- signaux des modules vols et avions ---------- */

void on_btn_admin_clicked (GtkButton *button, gpointer user_data)
{
  vols_on_btn_admin_clicked (button, user_data);
}

void on_btn_passager_clicked (GtkButton *button, gpointer user_data)
{
  vols_on_btn_passager_clicked (button, user_data);
}

void on_btn_retour_admin_clicked (GtkButton *button, gpointer user_data)
{
  vols_on_btn_retour_admin_clicked (button, user_data);
}

void on_btn_rechercher_admin_clicked (GtkButton *button, gpointer user_data)
{
  vols_on_btn_rechercher_admin_clicked (button, user_data);
}

void on_btn_filtrer_clicked (GtkButton *button, gpointer user_data)
{
  vols_on_btn_filtrer_clicked (button, user_data);
}

void on_btn_actualiser_clicked (GtkButton *button, gpointer user_data)
{
  vols_on_btn_actualiser_clicked (button, user_data);
}

void on_btn_ajouter_clicked (GtkButton *button, gpointer user_data)
{
  vols_on_btn_ajouter_clicked (button, user_data);
}

void on_btn_modifier_clicked (GtkButton *button, gpointer user_data)
{
  vols_on_btn_modifier_clicked (button, user_data);
}

void on_btn_supprimer_clicked (GtkButton *button, gpointer user_data)
{
  vols_on_btn_supprimer_clicked (button, user_data);
}

void on_btn_reinitialiser_clicked (GtkButton *button, gpointer user_data)
{
  vols_on_btn_reinitialiser_clicked (button, user_data);
}

void on_btn_calculer_duree_clicked (GtkButton *button, gpointer user_data)
{
  vols_on_btn_calculer_duree_clicked (button, user_data);
}

void on_btn_details_admin_clicked (GtkButton *button, gpointer user_data)
{
  vols_on_btn_details_admin_clicked (button, user_data);
}

void on_tree_admin_cursor_changed (GtkTreeView *treeview, gpointer user_data)
{
  vols_on_tree_admin_cursor_changed (treeview, user_data);
}

void on_btn_affecter_avion_clicked (GtkButton *button, gpointer user_data)
{
  vols_on_btn_affecter_avion_clicked (button, user_data);
}

void on_btn_verifier_coherence_clicked (GtkButton *button, gpointer user_data)
{
  vols_on_btn_verifier_coherence_clicked (button, user_data);
}

void on_btn_annuler_cascade_clicked (GtkButton *button, gpointer user_data)
{
  vols_on_btn_annuler_cascade_clicked (button, user_data);
}

void on_btn_liberer_avion_clicked (GtkButton *button, gpointer user_data)
{
  vols_on_btn_liberer_avion_clicked (button, user_data);
}

void on_btn_liberer_equipage_clicked (GtkButton *button, gpointer user_data)
{
  vols_on_btn_liberer_equipage_clicked (button, user_data);
}

void on_btn_exporter_clicked (GtkButton *button, gpointer user_data)
{
  vols_on_btn_exporter_clicked (button, user_data);
}

void on_btn_retour_passager_clicked (GtkButton *button, gpointer user_data)
{
  vols_on_btn_retour_passager_clicked (button, user_data);
}

void on_btn_rechercher_passager_clicked (GtkButton *button, gpointer user_data)
{
  vols_on_btn_rechercher_passager_clicked (button, user_data);
}

void on_btn_effacer_recherche_clicked (GtkButton *button, gpointer user_data)
{
  vols_on_btn_effacer_recherche_clicked (button, user_data);
}

void on_btn_details_passager_clicked (GtkButton *button, gpointer user_data)
{
  vols_on_btn_details_passager_clicked (button, user_data);
}

void on_btn_actualiser_passager_clicked (GtkButton *button, gpointer user_data)
{
  vols_on_btn_actualiser_passager_clicked (button, user_data);
}

void on_btnVerifierMaintenance_clicked (GtkButton *button, gpointer user_data)
{
  avions_on_btnVerifierMaintenance_clicked (button, user_data);
}

void on_btnFinMaintenance_clicked (GtkButton *button, gpointer user_data)
{
  avions_on_btnFinMaintenance_clicked (button, user_data);
}

void on_btnRechercherDispo_clicked (GtkButton *button, gpointer user_data)
{
  avions_on_btnRechercherDispo_clicked (button, user_data);
}

void on_btnSelectionnerAvion_clicked (GtkButton *button, gpointer user_data)
{
  avions_on_btnSelectionnerAvion_clicked (button, user_data);
}

void on_btnRechercher_clicked (GtkButton *button, gpointer user_data)
{
  avions_on_btnRechercher_clicked (button, user_data);
}

void on_checkFiltreDisponibles_toggled (GtkToggleButton *togglebutton, gpointer user_data)
{
  avions_on_checkFiltreDisponibles_toggled (togglebutton, user_data);
}

void on_btnFiltrer_clicked (GtkButton *button, gpointer user_data)
{
  avions_on_btnFiltrer_clicked (button, user_data);
}

void on_btnAjouter_clicked (GtkButton *button, gpointer user_data)
{
  avions_on_btnAjouter_clicked (button, user_data);
}

void on_btnModifier_clicked (GtkButton *button, gpointer user_data)
{
  avions_on_btnModifier_clicked (button, user_data);
}

void on_btnSupprimer_clicked (GtkButton *button, gpointer user_data)
{
  avions_on_btnSupprimer_clicked (button, user_data);
}

void on_btnAfficher_clicked (GtkButton *button, gpointer user_data)
{
  avions_on_btnAfficher_clicked (button, user_data);
}

void on_btnVider_clicked (GtkButton *button, gpointer user_data)
{
  avions_on_btnVider_clicked (button, user_data);
}

void on_btnHistorique_clicked (GtkButton *button, gpointer user_data)
{
  avions_on_btnHistorique_clicked (button, user_data);
}

void on_btnRetourAdmin_clicked (GtkButton *button, gpointer user_data)
{
  avions_on_btnRetourAdmin_clicked (button, user_data);
}

void on_btnAjouterInter_clicked (GtkButton *button, gpointer user_data)
{
  avions_on_btnAjouterInter_clicked (button, user_data);
}

void on_btnSupprimerInter_clicked (GtkButton *button, gpointer user_data)
{
  avions_on_btnSupprimerInter_clicked (button, user_data);
}

void on_btnActualiserHistorique_clicked (GtkButton *button, gpointer user_data)
{
  avions_on_btnActualiserHistorique_clicked (button, user_data);
}

void on_btnFermerHistorique_clicked (GtkButton *button, gpointer user_data)
{
  avions_on_btnFermerHistorique_clicked (button, user_data);
}

void on_btnOkMaintenance_clicked (GtkButton *button, gpointer user_data)
{
  avions_on_btnOkMaintenance_clicked (button, user_data);
}

void on_btnRechercherPN_clicked (GtkButton *button, gpointer user_data)
{
  avions_on_btnRechercherPN_clicked (button, user_data);
}

void on_btnAfficherDetailsPN_clicked (GtkButton *button, gpointer user_data)
{
  avions_on_btnAfficherDetailsPN_clicked (button, user_data);
}

void on_btnFermerPN_clicked (GtkButton *button, gpointer user_data)
{
  avions_on_btnFermerPN_clicked (button, user_data);
}

