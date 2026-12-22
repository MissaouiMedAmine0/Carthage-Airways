#ifdef HAVE_CONFIG_H
#  include <config.h>
#endif

#include <gtk/gtk.h>
#include <stdio.h>
#include <string.h>
#include <strings.h>
#include <stdlib.h>

#include "callbacks.h"
#include "interface.h"
#include "support.h"
#include "passager.h"

/* ================= Utilitaires ================= */

static void message(GtkWidget *w, GtkMessageType type, const char *txt)
{
    GtkWidget *d = gtk_message_dialog_new(
        GTK_WINDOW(gtk_widget_get_toplevel(w)),
        GTK_DIALOG_MODAL, type, GTK_BUTTONS_OK, "%s", txt);
    gtk_dialog_run(GTK_DIALOG(d));
    gtk_widget_destroy(d);
}

static const char *texte(GtkWidget *w, const char *nom)
{
    GtkWidget *e = lookup_widget(w, nom);
    if (!e) {
        g_print("ERREUR : widget introuvable : %s\n", nom);
        return "";
    }
    return gtk_entry_get_text(GTK_ENTRY(e));
}

/* ================= Formulaire ================= */

static void lire_formulaire(GtkWidget *w, Passager *p)
{
    gchar *nat;

    memset(p, 0, sizeof *p);
    snprintf(p->id,      sizeof p->id,      "%s", texte(w, "entryId"));
    snprintf(p->nom,     sizeof p->nom,     "%s", texte(w, "entryNom"));
    snprintf(p->prenom,  sizeof p->prenom,  "%s", texte(w, "entryPrenom"));
    snprintf(p->email,   sizeof p->email,   "%s", texte(w, "entryEmail"));
    snprintf(p->tel,     sizeof p->tel,     "%s", texte(w, "entryTel"));
    snprintf(p->adresse, sizeof p->adresse, "%s", texte(w, "entryAdresse"));
    g_strdelimit(p->adresse, ";\n", ' ');
    g_strdelimit(p->nom, ";\n", ' ');
    g_strdelimit(p->prenom, ";\n", ' ');

    p->jour  = gtk_spin_button_get_value_as_int(GTK_SPIN_BUTTON(lookup_widget(w, "spinJour")));
    p->mois  = gtk_spin_button_get_value_as_int(GTK_SPIN_BUTTON(lookup_widget(w, "spinMois")));
    p->annee = gtk_spin_button_get_value_as_int(GTK_SPIN_BUTTON(lookup_widget(w, "spinAnnee")));

    strcpy(p->sexe, gtk_toggle_button_get_active(
        GTK_TOGGLE_BUTTON(lookup_widget(w, "radioHomme"))) ? "Homme" : "Femme");

    nat = gtk_combo_box_get_active_text(GTK_COMBO_BOX(lookup_widget(w, "comboNationalite")));
    snprintf(p->nationalite, sizeof p->nationalite, "%s", nat ? nat : "Tunisienne");
    g_free(nat);

    p->pmr = 0;
    p->newsletter = 0;

    g_print("LU : id=%s nom=%s prenom=%s %d/%d/%d %s %s email=%s tel=%s adr=%s\n",
        p->id, p->nom, p->prenom, p->jour, p->mois, p->annee,
        p->sexe, p->nationalite, p->email, p->tel, p->adresse);
}

static int valider(GtkWidget *w, Passager p)
{
    if (strlen(p.id) < 6 || strspn(p.id,
        "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz") != strlen(p.id)) {
        message(w, GTK_MESSAGE_WARNING, "ID invalide (6 caracteres min, lettres/chiffres).");
        return 0;
    }
    if (strlen(p.nom) == 0 || strlen(p.prenom) == 0) {
        message(w, GTK_MESSAGE_WARNING, "Nom et prenom obligatoires.");
        return 0;
    }
    if (!date_valide(p.jour, p.mois, p.annee)) {
        message(w, GTK_MESSAGE_WARNING, "Date de naissance invalide.");
        return 0;
    }
    if (strchr(p.email, '@') == NULL || strrchr(p.email, '.') < strchr(p.email, '@')) {
        message(w, GTK_MESSAGE_WARNING, "Email invalide.");
        return 0;
    }
    if (strlen(p.tel) != 8 || strspn(p.tel, "0123456789") != 8) {
        message(w, GTK_MESSAGE_WARNING, "Le telephone doit contenir 8 chiffres.");
        return 0;
    }
    if (strlen(p.adresse) == 0) {
        message(w, GTK_MESSAGE_WARNING, "Adresse obligatoire.");
        return 0;
    }
    return 1;
}

static void combo_set_text(GtkWidget *combo, const char *txt)
{
    GtkTreeModel *m = gtk_combo_box_get_model(GTK_COMBO_BOX(combo));
    GtkTreeIter it;
    gboolean ok = gtk_tree_model_get_iter_first(m, &it);
    gint i = 0;
    while (ok) {
        gchar *s = NULL;
        gtk_tree_model_get(m, &it, 0, &s, -1);
        if (s && strcmp(s, txt) == 0) {
            g_free(s);
            gtk_combo_box_set_active(GTK_COMBO_BOX(combo), i);
            return;
        }
        g_free(s);
        ok = gtk_tree_model_iter_next(m, &it);
        i++;
    }
}

static void remplir_formulaire(GtkWidget *w, Passager p)
{
    char txt[100];

    gtk_entry_set_text(GTK_ENTRY(lookup_widget(w, "entryId")),      p.id);
    gtk_entry_set_text(GTK_ENTRY(lookup_widget(w, "entryNom")),     p.nom);
    gtk_entry_set_text(GTK_ENTRY(lookup_widget(w, "entryPrenom")),  p.prenom);
    gtk_entry_set_text(GTK_ENTRY(lookup_widget(w, "entryEmail")),   p.email);
    gtk_entry_set_text(GTK_ENTRY(lookup_widget(w, "entryTel")),     p.tel);
    gtk_entry_set_text(GTK_ENTRY(lookup_widget(w, "entryAdresse")), p.adresse);
    gtk_entry_set_text(GTK_ENTRY(lookup_widget(w, "entryMotif")),   p.motif);

    gtk_spin_button_set_value(GTK_SPIN_BUTTON(lookup_widget(w, "spinJour")),  p.jour);
    gtk_spin_button_set_value(GTK_SPIN_BUTTON(lookup_widget(w, "spinMois")),  p.mois);
    gtk_spin_button_set_value(GTK_SPIN_BUTTON(lookup_widget(w, "spinAnnee")), p.annee);

    if (strcmp(p.sexe, "Femme") == 0)
        gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(lookup_widget(w, "radioFemme")), TRUE);
    else
        gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(lookup_widget(w, "radioHomme")), TRUE);

    combo_set_text(lookup_widget(w, "comboNationalite"), p.nationalite);
    gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(lookup_widget(w, "checkBloque")), p.bloque);

    /* Programme de fidelite */
    sprintf(txt, "%d", p.points);
    gtk_label_set_text(GTK_LABEL(lookup_widget(w, "XYlabelSoldePoints")), txt);
    gtk_label_set_text(GTK_LABEL(lookup_widget(w, "XYlabelNiveau")), niveau_fidelite(p.points));
    sprintf(txt, "%d %%", remise(p.points));
    gtk_label_set_text(GTK_LABEL(lookup_widget(w, "XYlabelRemise")), txt);
}

/* ================= Tableau ================= */

static void sur_selection(GtkTreeView *tv, gpointer data)
{
    GtkTreeModel *model;
    GtkTreeIter it;
    gchar *id = NULL;
    Passager p;

    if (gtk_tree_selection_get_selected(gtk_tree_view_get_selection(tv), &model, &it)) {
        gtk_tree_model_get(model, &it, 0, &id, -1);
        if (id && chercher_passager(id, &p))
            remplir_formulaire(GTK_WIDGET(tv), p);
        g_free(id);
    }
}

static void afficher_passagers(GtkWidget *liste, Passager *t, int n)
{
    GtkListStore *store;
    GtkTreeIter it;
    char naiss[20];
    int i;

    if (gtk_tree_view_get_model(GTK_TREE_VIEW(liste)) == NULL) {
        const char *titres[] = {"ID","Nom","Prenom","Naissance","Nationalite",
                                "Email","Telephone","Fidelite","Statut"};
        for (i = 0; i < 9; i++) {
            GtkCellRenderer *r = gtk_cell_renderer_text_new();
            gtk_tree_view_append_column(GTK_TREE_VIEW(liste),
                gtk_tree_view_column_new_with_attributes(titres[i], r, "text", i, NULL));
        }
    }
    if (!g_object_get_data(G_OBJECT(liste), "sel_connecte")) {
        g_signal_connect(liste, "cursor-changed", G_CALLBACK(sur_selection), NULL);
        g_object_set_data(G_OBJECT(liste), "sel_connecte", GINT_TO_POINTER(1));
    }

    store = gtk_list_store_new(9, G_TYPE_STRING, G_TYPE_STRING, G_TYPE_STRING,
        G_TYPE_STRING, G_TYPE_STRING, G_TYPE_STRING, G_TYPE_STRING,
        G_TYPE_STRING, G_TYPE_STRING);
    for (i = 0; i < n; i++) {
        sprintf(naiss, "%02d/%02d/%04d", t[i].jour, t[i].mois, t[i].annee);
        gtk_list_store_append(store, &it);
        gtk_list_store_set(store, &it, 0, t[i].id, 1, t[i].nom, 2, t[i].prenom,
            3, naiss, 4, t[i].nationalite, 5, t[i].email, 6, t[i].tel,
            7, niveau_fidelite(t[i].points),
            8, t[i].bloque ? "Bloque" : "Actif", -1);
    }
    gtk_tree_view_set_model(GTK_TREE_VIEW(liste), GTK_TREE_MODEL(store));
    g_object_unref(store);
}

/* Relit le fichier, applique recherche + filtre + tri */
static void rafraichir(GtkWidget *w)
{
    Passager *t = malloc(MAX_PASSAGERS * sizeof(Passager));
    Passager *r = malloc(MAX_PASSAGERS * sizeof(Passager));
    int n = charger_tous(t, MAX_PASSAGERS);
    const char *crit = texte(w, "entryRecherche");
    int bloques = gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(lookup_widget(w, "checkFiltreBloques")));
    int croiss  = gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(lookup_widget(w, "radioTriCroissant")));
    int m = filtrer(t, n, crit, bloques, r);

    trier_par_nom(r, m, croiss);
    afficher_passagers(lookup_widget(w, "treeviewPassagers"), r, m);
    free(t);
    free(r);
}

/* ================= Ajouter / Modifier / Supprimer ================= */

void
on_XYbtnAjouter_clicked (GtkButton *button, gpointer user_data)
{
    GtkWidget *w = GTK_WIDGET(button);
    Passager p;
    int res;

    g_print("CLIC AJOUTER\n");
    lire_formulaire(w, &p);
    if (!valider(w, p)) return;

    res = ajouter_passager(p);
    g_print("ajouter_passager -> %d\n", res);
    if (res == 1) {
        message(w, GTK_MESSAGE_INFO, "Passager ajoute.");
        rafraichir(w);
    } else if (res == 0)
        message(w, GTK_MESSAGE_ERROR, "Cet ID existe deja.");
    else
        message(w, GTK_MESSAGE_ERROR, "Cet email est deja utilise.");
}

void
on_XYbtnModifier_clicked (GtkButton *button, gpointer user_data)
{
    GtkWidget *w = GTK_WIDGET(button);
    Passager p;
    int res;

    g_print("CLIC MODIFIER\n");
    lire_formulaire(w, &p);
    if (!valider(w, p)) return;

    res = modifier_passager(p.id, p);
    g_print("modifier_passager -> %d\n", res);
    if (res == 1) {
        message(w, GTK_MESSAGE_INFO, "Passager modifie.");
        rafraichir(w);
    } else if (res == 0)
        message(w, GTK_MESSAGE_ERROR, "Passager introuvable (l'ID ne peut pas etre change).");
    else
        message(w, GTK_MESSAGE_ERROR, "Email deja utilise par un autre passager.");
}

void
on_XYbtnSupprimer_clicked (GtkButton *button, gpointer user_data)
{
    GtkWidget *w = GTK_WIDGET(button), *d;
    char id[20];
    gint rep;

    g_print("CLIC SUPPRIMER\n");
    snprintf(id, sizeof id, "%s", texte(w, "entryId"));
    if (strlen(id) == 0) {
        message(w, GTK_MESSAGE_WARNING, "Selectionnez un passager dans la liste.");
        return;
    }
    d = gtk_message_dialog_new(GTK_WINDOW(gtk_widget_get_toplevel(w)),
            GTK_DIALOG_MODAL, GTK_MESSAGE_QUESTION, GTK_BUTTONS_YES_NO,
            "Supprimer le passager %s ?", id);
    rep = gtk_dialog_run(GTK_DIALOG(d));
    gtk_widget_destroy(d);
    if (rep != GTK_RESPONSE_YES) return;

    if (supprimer_passager(id)) {
        message(w, GTK_MESSAGE_INFO, "Passager supprime.");
        on_XYbtnVider_clicked(button, NULL);
        rafraichir(w);
    } else
        message(w, GTK_MESSAGE_ERROR, "Passager introuvable.");
}

void
on_XYbtnVider_clicked (GtkButton *button, gpointer user_data)
{
    GtkWidget *w = GTK_WIDGET(button);
    const char *champs[] = {"entryId","entryNom","entryPrenom","entryEmail",
                            "entryTel","entryAdresse","entryMotif"};
    int i;

    g_print("CLIC VIDER\n");
    for (i = 0; i < 7; i++)
        gtk_entry_set_text(GTK_ENTRY(lookup_widget(w, champs[i])), "");
    gtk_spin_button_set_value(GTK_SPIN_BUTTON(lookup_widget(w, "spinJour")), 1);
    gtk_spin_button_set_value(GTK_SPIN_BUTTON(lookup_widget(w, "spinMois")), 1);
    gtk_spin_button_set_value(GTK_SPIN_BUTTON(lookup_widget(w, "spinAnnee")), 2000);
    gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(lookup_widget(w, "radioHomme")), TRUE);
    gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(lookup_widget(w, "checkBloque")), FALSE);
    gtk_label_set_text(GTK_LABEL(lookup_widget(w, "XYlabelSoldePoints")), "0");
    gtk_label_set_text(GTK_LABEL(lookup_widget(w, "XYlabelNiveau")), "Standard");
    gtk_label_set_text(GTK_LABEL(lookup_widget(w, "XYlabelRemise")), "0 %");
}

/* ================= Afficher / Rechercher / Trier / Filtre ================= */

void
on_XYbtnAfficher_clicked (GtkButton *button, gpointer user_data)
{
    g_print("CLIC AFFICHER\n");
    rafraichir(GTK_WIDGET(button));
}

void
on_XYbtnRechercher_clicked (GtkButton *button, gpointer user_data)
{
    g_print("CLIC RECHERCHER\n");
    rafraichir(GTK_WIDGET(button));
}

void
on_XYbtnTrier_clicked (GtkButton *button, gpointer user_data)
{
    g_print("CLIC TRIER\n");
    rafraichir(GTK_WIDGET(button));
}

void
on_XYcheckFiltreBloques_toggled (GtkToggleButton *togglebutton, gpointer user_data)
{
    g_print("TOGGLE FILTRE BLOQUES\n");
    rafraichir(GTK_WIDGET(togglebutton));
}

/* ================= Blocage / reactivation ================= */

void
on_XYbtnBloquer_clicked (GtkButton *button, gpointer user_data)
{
    GtkWidget *w = GTK_WIDGET(button);
    char id[20], motif[100];

    g_print("CLIC BLOQUER\n");
    snprintf(id,    sizeof id,    "%s", texte(w, "entryId"));
    snprintf(motif, sizeof motif, "%s", texte(w, "entryMotif"));
    g_strdelimit(motif, ";\n", ' ');

    if (strlen(id) == 0) {
        message(w, GTK_MESSAGE_WARNING, "Selectionnez un passager.");
        return;
    }
    if (strlen(motif) == 0) {
        message(w, GTK_MESSAGE_WARNING, "Saisissez le motif du blocage.");
        return;
    }
    if (bloquer(id, motif)) {
        gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(lookup_widget(w, "checkBloque")), TRUE);
        message(w, GTK_MESSAGE_INFO, "Compte bloque.");
        rafraichir(w);
    } else
        message(w, GTK_MESSAGE_ERROR, "Passager introuvable.");
}

void
on_XYbtnReactiver_clicked (GtkButton *button, gpointer user_data)
{
    GtkWidget *w = GTK_WIDGET(button);
    char id[20];

    g_print("CLIC REACTIVER\n");
    snprintf(id, sizeof id, "%s", texte(w, "entryId"));
    if (strlen(id) == 0) {
        message(w, GTK_MESSAGE_WARNING, "Selectionnez un passager.");
        return;
    }
    if (!est_bloque(id, NULL)) {
        message(w, GTK_MESSAGE_INFO, "Ce compte n'est pas bloque.");
        return;
    }
    if (reactiver(id)) {
        gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(lookup_widget(w, "checkBloque")), FALSE);
        gtk_entry_set_text(GTK_ENTRY(lookup_widget(w, "entryMotif")), "");
        message(w, GTK_MESSAGE_INFO, "Compte reactive.");
        rafraichir(w);
    } else
        message(w, GTK_MESSAGE_ERROR, "Passager introuvable.");
}

/* ================= Statistiques (a brancher a l'etape suivante) ================= */

void
on_XYbtnStatistiques_clicked (GtkButton *button, gpointer user_data)
{
    g_print("CLIC STATISTIQUES\n");
}

void
on_XYbtnClasser_clicked (GtkButton *button, gpointer user_data)
{
    g_print("CLIC CLASSER\n");
}

void
on_XYbtnActualiserStats_clicked (GtkButton *button, gpointer user_data)
{
    g_print("CLIC ACTUALISER STATS\n");
}

/* ================= Fermetures de fenetres ================= */

void
on_XYbtnRetourAdmin_clicked (GtkButton *button, gpointer user_data)
{
    gtk_widget_destroy(gtk_widget_get_toplevel(GTK_WIDGET(button)));
}

void
on_XYbtnFermerStats_clicked (GtkButton *button, gpointer user_data)
{
    gtk_widget_destroy(gtk_widget_get_toplevel(GTK_WIDGET(button)));
}

void
on_XYbtnOkBloque_clicked (GtkButton *button, gpointer user_data)
{
    gtk_widget_destroy(gtk_widget_get_toplevel(GTK_WIDGET(button)));
}
