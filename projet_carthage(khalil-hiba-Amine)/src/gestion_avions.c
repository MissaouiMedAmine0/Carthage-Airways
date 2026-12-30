#ifdef HAVE_CONFIG_H
#  include <config.h>
#endif

#include <gtk/gtk.h>
#include <string.h>
#include <stdio.h>
#include <time.h>

#include "gestion_avions.h"
#include "interface.h"
#include "support.h"
#include "fond.h"
#include "GestionAvion.h"

#define FICHIER_AVIONS        "avions.txt"
#define FICHIER_CRENEAUX      "creneaux.txt"
#define FICHIER_INTERVENTIONS "interventions.txt"


/* ================================================================
 *  Fonctions d'aide
 * ================================================================ */

static void mettre_label(GtkWidget *w, const char *nom, const char *msg)
{
    GtkWidget *label = lookup_widget(w, nom);
    if (label != NULL)
        gtk_label_set_text(GTK_LABEL(label), msg);
}

static void afficher_message(GtkWidget *w, const char *msg)
{
    mettre_label(w, "labelMessageAvion", msg);
}

static int lire_spin(GtkWidget *w, const char *nom)
{
    return gtk_spin_button_get_value_as_int(GTK_SPIN_BUTTON(lookup_widget(w, nom)));
}

static void ecrire_spin(GtkWidget *w, const char *nom, int valeur)
{
    gtk_spin_button_set_value(GTK_SPIN_BUTTON(lookup_widget(w, nom)), valeur);
}

static Date lire_date(GtkWidget *w, const char *j, const char *m, const char *a)
{
    Date d;
    d.jour  = lire_spin(w, j);
    d.mois  = lire_spin(w, m);
    d.annee = lire_spin(w, a);
    return d;
}

static void ecrire_date(GtkWidget *w, const char *j, const char *m, const char *a, Date d)
{
    ecrire_spin(w, j, d.jour);
    ecrire_spin(w, m, d.mois);
    ecrire_spin(w, a, d.annee);
}

static Date date_du_jour(void)
{
    Date d;
    time_t t = time(NULL);
    struct tm *lt = localtime(&t);
    d.jour  = lt->tm_mday;
    d.mois  = lt->tm_mon + 1;
    d.annee = lt->tm_year + 1900;
    return d;
}

/* le fichier texte ne supporte pas les espaces : ' ' <-> '_' */
static void remplacer_espaces(char *s)
{
    for (; *s; s++)
        if (*s == ' ') *s = '_';
}

static void restaurer_espaces(char *s)
{
    for (; *s; s++)
        if (*s == '_') *s = ' ';
}

/* copie un texte du fichier vers l'affichage (underscores -> espaces) */
static void copie_affichage(char *dest, size_t taille, const char *src)
{
    g_strlcpy(dest, src, taille);
    restaurer_espaces(dest);
}

/* lit une entry, sans espaces au début/fin, dans dest */
static void lire_texte(GtkWidget *w, const char *nom, char *dest, size_t taille)
{
    gchar *copie = g_strdup(gtk_entry_get_text(GTK_ENTRY(lookup_widget(w, nom))));
    g_strstrip(copie);
    g_strlcpy(dest, copie, taille);
    g_free(copie);
}

static void ecrire_texte(GtkWidget *w, const char *nom, const char *texte)
{
    gtk_entry_set_text(GTK_ENTRY(lookup_widget(w, nom)), texte);
}

/* lit l'id saisi dans entryIdAvion (espaces -> underscores) */
static int lire_id(GtkWidget *w, char *dest, size_t taille)
{
    lire_texte(w, "entryIdAvion", dest, taille);
    remplacer_espaces(dest);
    return dest[0] != '\0';
}

/* sélectionne dans une combo le texte donné (aucun si absent) */
static void combo_choisir(GtkWidget *combo, const char *texte)
{
    GtkTreeModel *model = gtk_combo_box_get_model(GTK_COMBO_BOX(combo));
    GtkTreeIter it;
    int i = 0;

    gtk_combo_box_set_active(GTK_COMBO_BOX(combo), -1);
    if (!gtk_tree_model_get_iter_first(model, &it))
        return;
    do
    {
        gchar *s = NULL;
        gtk_tree_model_get(model, &it, 0, &s, -1);
        if (s != NULL && strcmp(s, texte) == 0)
        {
            gtk_combo_box_set_active(GTK_COMBO_BOX(combo), i);
            g_free(s);
            return;
        }
        g_free(s);
        i++;
    } while (gtk_tree_model_iter_next(model, &it));
}


/* ================================================================
 *  Aide pour les GtkTreeView (listes)
 * ================================================================ */

static const char *TITRES_AVIONS[12] = {
    "Id", "Immatriculation", "Modèle", "Constructeur", "Capacité",
    "Réservées", "Dispo", "Année", "État", "Dernière révision",
    "Échéance", "Heures de vol"
};

static const char *TITRES_PN[7] = {
    "Id", "Immatriculation", "Modèle", "Constructeur", "Capacité",
    "Places dispo", "État"
};

static const char *TITRES_INTER[4] = {
    "Date", "Type", "Durée (h)", "Coût (DT)"
};

/* crée les colonnes (une seule fois) et un nouveau modèle vide */
static GtkListStore *preparer_liste(GtkWidget *tv, const char *titres[], int n)
{
    GtkListStore *store;
    GType *types;
    int i;

    if (gtk_tree_view_get_column(GTK_TREE_VIEW(tv), 0) == NULL)
    {
        for (i = 0; i < n; i++)
        {
            GtkCellRenderer *r = gtk_cell_renderer_text_new();
            GtkTreeViewColumn *c = gtk_tree_view_column_new_with_attributes(titres[i], r, "text", i, NULL);
            gtk_tree_view_column_set_resizable(c, TRUE);
            gtk_tree_view_append_column(GTK_TREE_VIEW(tv), c);
        }
    }

    types = g_new(GType, n);
    for (i = 0; i < n; i++)
        types[i] = G_TYPE_STRING;
    store = gtk_list_store_newv(n, types);
    g_free(types);

    gtk_tree_view_set_model(GTK_TREE_VIEW(tv), GTK_TREE_MODEL(store));
    g_object_unref(store);          /* la vue garde sa propre référence */
    return store;
}

/* id (colonne 0) de la ligne sélectionnée */
static int id_selectionne(GtkWidget *tv, char *dest, size_t taille)
{
    GtkTreeSelection *sel = gtk_tree_view_get_selection(GTK_TREE_VIEW(tv));
    GtkTreeModel *model = NULL;
    GtkTreeIter it;
    gchar *s = NULL;

    if (!gtk_tree_selection_get_selected(sel, &model, &it))
        return 0;
    gtk_tree_model_get(model, &it, 0, &s, -1);
    if (s == NULL)
        return 0;
    g_strlcpy(dest, s, taille);
    g_free(s);
    return 1;
}

/* liste complète (fenêtre admin) */
static void afficher_liste_avions(GtkWidget *tv, Avion tab[], int n)
{
    GtkListStore *store = preparer_liste(tv, TITRES_AVIONS, 12);
    GtkTreeIter it;
    int i;

    for (i = 0; i < n; i++)
    {
        char mo[40], co[24], et[24];
        char cap[16], res[16], dis[16], an[16], hv[16], rev[16], ech[16];

        copie_affichage(mo, sizeof(mo), tab[i].modele);
        copie_affichage(co, sizeof(co), tab[i].constructeur);
        copie_affichage(et, sizeof(et), tab[i].etat);
        g_snprintf(cap, sizeof(cap), "%d", tab[i].capaciteMax);
        g_snprintf(res, sizeof(res), "%d", tab[i].placesReservees);
        g_snprintf(dis, sizeof(dis), "%d", calculerPlacesDispo(tab[i]));
        g_snprintf(an,  sizeof(an),  "%d", tab[i].anneeService);
        g_snprintf(hv,  sizeof(hv),  "%d", tab[i].heuresVol);
        g_snprintf(rev, sizeof(rev), "%02d/%02d/%04d", tab[i].derniereRevision.jour,
                   tab[i].derniereRevision.mois, tab[i].derniereRevision.annee);
        g_snprintf(ech, sizeof(ech), "%02d/%02d/%04d", tab[i].prochaineEcheance.jour,
                   tab[i].prochaineEcheance.mois, tab[i].prochaineEcheance.annee);

        gtk_list_store_append(store, &it);
        gtk_list_store_set(store, &it,
                           0, tab[i].id, 1, tab[i].immatriculation, 2, mo, 3, co,
                           4, cap, 5, res, 6, dis, 7, an, 8, et,
                           9, rev, 10, ech, 11, hv, -1);
    }
}

/* liste simplifiée (fenêtre consultation) */
static void afficher_liste_pn(GtkWidget *tv, Avion tab[], int n)
{
    GtkListStore *store = preparer_liste(tv, TITRES_PN, 7);
    GtkTreeIter it;
    int i;

    for (i = 0; i < n; i++)
    {
        char mo[40], co[24], et[24], cap[16], dis[16];

        copie_affichage(mo, sizeof(mo), tab[i].modele);
        copie_affichage(co, sizeof(co), tab[i].constructeur);
        copie_affichage(et, sizeof(et), tab[i].etat);
        g_snprintf(cap, sizeof(cap), "%d", tab[i].capaciteMax);
        g_snprintf(dis, sizeof(dis), "%d", calculerPlacesDispo(tab[i]));

        gtk_list_store_append(store, &it);
        gtk_list_store_set(store, &it,
                           0, tab[i].id, 1, tab[i].immatriculation, 2, mo, 3, co,
                           4, cap, 5, dis, 6, et, -1);
    }
}


/* ================================================================
 *  Formulaire avion  <->  structure Avion
 * ================================================================ */

static void maj_places(GtkWidget *w)
{
    int cap = lire_spin(w, "spinCapaciteMax");
    int res = lire_spin(w, "spinPlacesReservees");
    gchar *txt = g_strdup_printf("<b>%d</b>   (Capacité − Réservées)", cap - res);
    gtk_label_set_markup(GTK_LABEL(lookup_widget(w, "labelPlacesDispo")), txt);
    g_free(txt);
}

/* la capacité ou les places réservées ont changé */
static void avions_on_spin_places_changed(GtkSpinButton *spin, gpointer user_data)
{
    GtkWidget *w = GTK_WIDGET(spin);
    int cap = lire_spin(w, "spinCapaciteMax");

    gtk_spin_button_set_range(GTK_SPIN_BUTTON(lookup_widget(w, "spinPlacesReservees")), 0, cap);
    maj_places(w);
}

/* lit le formulaire : retourne 1 si tous les champs texte/combos sont remplis */
static int lire_formulaire(GtkWidget *w, Avion *a)
{
    gchar *constructeur, *etat;

    memset(a, 0, sizeof(*a));

    lire_texte(w, "entryIdAvion", a->id, sizeof(a->id));
    lire_texte(w, "entryImmatriculation", a->immatriculation, sizeof(a->immatriculation));
    lire_texte(w, "entryModele", a->modele, sizeof(a->modele));

    constructeur = gtk_combo_box_get_active_text(GTK_COMBO_BOX(lookup_widget(w, "comboConstructeur")));
    etat         = gtk_combo_box_get_active_text(GTK_COMBO_BOX(lookup_widget(w, "comboEtat")));

    if (a->id[0] == '\0' || a->immatriculation[0] == '\0' || a->modele[0] == '\0'
        || constructeur == NULL || etat == NULL)
    {
        g_free(constructeur);
        g_free(etat);
        return 0;
    }
    g_strlcpy(a->constructeur, constructeur, sizeof(a->constructeur));
    g_strlcpy(a->etat, etat, sizeof(a->etat));
    g_free(constructeur);
    g_free(etat);

    remplacer_espaces(a->id);
    remplacer_espaces(a->immatriculation);
    remplacer_espaces(a->modele);
    remplacer_espaces(a->constructeur);

    a->capaciteMax     = lire_spin(w, "spinCapaciteMax");
    a->placesReservees = lire_spin(w, "spinPlacesReservees");
    a->anneeService    = lire_spin(w, "spinAnneeService");
    a->heuresVol       = lire_spin(w, "spinHeuresVol");

    a->derniereRevision  = lire_date(w, "spinJourRevision", "spinMoisRevision", "spinAnneeRevision");
    a->prochaineEcheance = lire_date(w, "spinJourEcheance", "spinMoisEcheance", "spinAnneeEcheance");
    return 1;
}

/* affiche un avion dans le formulaire */
static void charger_formulaire(GtkWidget *w, Avion a)
{
    char txt[40];

    ecrire_texte(w, "entryIdAvion", a.id);
    copie_affichage(txt, sizeof(txt), a.immatriculation);
    ecrire_texte(w, "entryImmatriculation", txt);
    copie_affichage(txt, sizeof(txt), a.modele);
    ecrire_texte(w, "entryModele", txt);

    combo_choisir(lookup_widget(w, "comboConstructeur"), a.constructeur);
    combo_choisir(lookup_widget(w, "comboEtat"), a.etat);

    /* capacité d'abord, pour que le maximum des places réservées soit correct */
    ecrire_spin(w, "spinCapaciteMax", a.capaciteMax);
    ecrire_spin(w, "spinPlacesReservees", a.placesReservees);
    ecrire_spin(w, "spinAnneeService", a.anneeService);
    ecrire_spin(w, "spinHeuresVol", a.heuresVol);
    ecrire_date(w, "spinJourRevision", "spinMoisRevision", "spinAnneeRevision", a.derniereRevision);
    ecrire_date(w, "spinJourEcheance", "spinMoisEcheance", "spinAnneeEcheance", a.prochaineEcheance);
    maj_places(w);
}

static void vider_formulaire(GtkWidget *w)
{
    ecrire_texte(w, "entryIdAvion", "");
    ecrire_texte(w, "entryImmatriculation", "");
    ecrire_texte(w, "entryModele", "");
    gtk_combo_box_set_active(GTK_COMBO_BOX(lookup_widget(w, "comboConstructeur")), -1);
    gtk_combo_box_set_active(GTK_COMBO_BOX(lookup_widget(w, "comboEtat")), -1);

    ecrire_spin(w, "spinCapaciteMax", 150);
    ecrire_spin(w, "spinPlacesReservees", 0);
    ecrire_spin(w, "spinAnneeService", 2020);
    ecrire_spin(w, "spinHeuresVol", 0);
    ecrire_spin(w, "spinJourRevision", 1);
    ecrire_spin(w, "spinMoisRevision", 1);
    ecrire_spin(w, "spinAnneeRevision", 2026);
    ecrire_spin(w, "spinJourEcheance", 1);
    ecrire_spin(w, "spinMoisEcheance", 1);
    ecrire_spin(w, "spinAnneeEcheance", 2027);

    mettre_label(w, "labelEtatMaintenance", "Aucune alerte");
    maj_places(w);
}

/* recharge toute la liste dans le treeview admin */
static void rafraichir_liste(GtkWidget *w)
{
    Avion tab[MAX_AVIONS];
    int n = chargerAvions(FICHIER_AVIONS, tab, MAX_AVIONS);
    afficher_liste_avions(lookup_widget(w, "treeviewAvions"), tab, n);
}

/* une ligne de la liste admin est sélectionnée : on remplit le formulaire */
static void avions_on_selection_avion_changed(GtkTreeSelection *sel, gpointer user_data)
{
    GtkWidget *tv = GTK_WIDGET(gtk_tree_selection_get_tree_view(sel));
    char id[16];
    Avion a;

    if (!id_selectionne(tv, id, sizeof(id)))
        return;
    a = rechercherAvion(FICHIER_AVIONS, id);
    if (a.id[0] != '\0')
        charger_formulaire(tv, a);
}

/* applique les critères de filtre à la liste */
static void appliquer_filtre(GtkWidget *w)
{
    Avion res[MAX_AVIONS];
    gchar *etat = gtk_combo_box_get_active_text(GTK_COMBO_BOX(lookup_widget(w, "comboFiltreEtat")));
    int capMin = lire_spin(w, "spinCapaciteMin");
    int dispo = gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(lookup_widget(w, "checkFiltreDisponibles")));
    int nb;
    gchar *msg;

    if (etat == NULL)
        etat = g_strdup("Tous");

    nb = filtrerAvions(FICHIER_AVIONS, res, etat, capMin, dispo ? 1 : 0);
    g_free(etat);

    afficher_liste_avions(lookup_widget(w, "treeviewAvions"), res, nb);
    msg = g_strdup_printf("%d avion(s) après filtrage.", nb);
    afficher_message(w, msg);
    g_free(msg);
}


/* ================================================================
 *  Initialisation des fenêtres (appelées depuis main.c)
 * ================================================================ */

void initialiser_fenetre_admin(GtkWidget *fenetre)
{
    GtkWidget *tv = lookup_widget(fenetre, "treeviewAvions");
    GtkTreeSelection *sel;
    Date auj = date_du_jour();

    g_signal_connect(lookup_widget(fenetre, "spinCapaciteMax"), "value-changed",
                     G_CALLBACK(avions_on_spin_places_changed), NULL);
    g_signal_connect(lookup_widget(fenetre, "spinPlacesReservees"), "value-changed",
                     G_CALLBACK(avions_on_spin_places_changed), NULL);

    /* colonnes + sélection d'une ligne => remplit le formulaire */
    preparer_liste(tv, TITRES_AVIONS, 12);
    sel = gtk_tree_view_get_selection(GTK_TREE_VIEW(tv));
    gtk_tree_selection_set_mode(sel, GTK_SELECTION_SINGLE);
    g_signal_connect(sel, "changed", G_CALLBACK(avions_on_selection_avion_changed), NULL);

    /* date du vol = aujourd'hui */
    ecrire_date(fenetre, "spinJourVol", "spinMoisVol", "spinAnneeVol", auj);

    maj_places(fenetre);
    rafraichir_liste(fenetre);
}

void initialiser_fenetre_consultation(GtkWidget *fenetre)
{
    Avion tab[MAX_AVIONS];
    int n = chargerAvions(FICHIER_AVIONS, tab, MAX_AVIONS);
    afficher_liste_pn(lookup_widget(fenetre, "treeviewAvionsPN"), tab, n);
}


/* ================================================================
 *  Callbacks : fenêtre AdminAvion
 * ================================================================ */

void
avions_on_btnVerifierMaintenance_clicked      (GtkButton       *button,
                                        gpointer         user_data)
{
    GtkWidget *w = GTK_WIDGET(button);
    char id[16];
    Avion a;
    int r;

    if (!lire_id(w, id, sizeof(id)))
    {
        afficher_message(w, "Saisissez ou sélectionnez d'abord un avion.");
        return;
    }

    r = verifierMaintenance(FICHIER_AVIONS, id, date_du_jour());
    a = rechercherAvion(FICHIER_AVIONS, id);

    if (r == -1)
    {
        afficher_message(w, "Erreur : avion introuvable.");
        mettre_label(w, "labelEtatMaintenance", "Avion introuvable");
    }
    else if (r == 1)
    {
        /* échéance atteinte : l'avion vient de passer en maintenance */
        GtkWidget *alerte = fond_appliquer (create_AvionEnMaintenance ());
        gchar *txt = g_strdup_printf("Avion : %s (%s)", a.id, a.immatriculation);

        gtk_label_set_text(GTK_LABEL(lookup_widget(alerte, "labelDetailMaintenance")), txt);
        g_free(txt);
        gtk_widget_show(alerte);

        mettre_label(w, "labelEtatMaintenance", "ÉCHÉANCE ATTEINTE - avion en maintenance");
        combo_choisir(lookup_widget(w, "comboEtat"), a.etat);
        afficher_message(w, "Échéance atteinte : l'avion est passé en maintenance.");
        rafraichir_liste(w);
    }
    else if (strcmp(a.etat, "En_Maintenance") == 0)
    {
        mettre_label(w, "labelEtatMaintenance", "Avion déjà en maintenance");
        afficher_message(w, "L'avion est déjà en maintenance.");
    }
    else
    {
        mettre_label(w, "labelEtatMaintenance", "Aucune alerte");
        afficher_message(w, "Aucune alerte : l'échéance n'est pas atteinte.");
    }
}


void
avions_on_btnFinMaintenance_clicked           (GtkButton       *button,
                                        gpointer         user_data)
{
    GtkWidget *w = GTK_WIDGET(button);
    char id[16];
    Date rev, ech;
    int r;

    if (!lire_id(w, id, sizeof(id)))
    {
        afficher_message(w, "Saisissez ou sélectionnez d'abord un avion.");
        return;
    }

    rev = lire_date(w, "spinJourRevision", "spinMoisRevision", "spinAnneeRevision");
    ech = lire_date(w, "spinJourEcheance", "spinMoisEcheance", "spinAnneeEcheance");

    r = finMaintenance(FICHIER_AVIONS, id, rev, ech);

    if (r == 1)
    {
        combo_choisir(lookup_widget(w, "comboEtat"), "Operationnel");
        mettre_label(w, "labelEtatMaintenance", "Aucune alerte");
        afficher_message(w, "Maintenance terminée : avion de nouveau opérationnel.");
        rafraichir_liste(w);
    }
    else if (r == 0)
        afficher_message(w, "Erreur : avion introuvable.");
    else
        afficher_message(w, "Erreur : dates invalides (l'échéance doit suivre la révision).");
}


void
avions_on_btnRechercherDispo_clicked          (GtkButton       *button,
                                        gpointer         user_data)
{
    GtkWidget *w = GTK_WIDGET(button);
    Avion res[MAX_AVIONS];
    Creneau c;
    int passagers, nb;
    gchar *msg;

    memset(&c, 0, sizeof(c));
    c.date     = lire_date(w, "spinJourVol", "spinMoisVol", "spinAnneeVol");
    c.heureDep = lire_spin(w, "spinHeureDep");
    c.minDep   = lire_spin(w, "spinMinDep");
    c.heureArr = lire_spin(w, "spinHeureArr");
    c.minArr   = lire_spin(w, "spinMinArr");
    passagers  = lire_spin(w, "spinPassagersPrevus");

    if (!dateValide(c.date))
    {
        afficher_message(w, "Erreur : date du vol invalide.");
        return;
    }
    if (enMinutes(c.heureArr, c.minArr) <= enMinutes(c.heureDep, c.minDep))
    {
        afficher_message(w, "Erreur : l'arrivée doit être après le départ.");
        return;
    }

    nb = rechercherAvionsDisponibles(FICHIER_AVIONS, FICHIER_CRENEAUX, c, passagers, res);
    afficher_liste_avions(lookup_widget(w, "treeviewAvions"), res, nb);

    msg = g_strdup_printf("%d avion(s) disponible(s) sur ce créneau.", nb);
    afficher_message(w, msg);
    g_free(msg);
}


void
avions_on_btnSelectionnerAvion_clicked        (GtkButton       *button,
                                        gpointer         user_data)
{
    GtkWidget *w = GTK_WIDGET(button);
    char id[16];
    Creneau c;
    int passagers, r;

    /* l'avion choisi = ligne sélectionnée, sinon l'id du formulaire */
    if (!id_selectionne(lookup_widget(w, "treeviewAvions"), id, sizeof(id))
        && !lire_id(w, id, sizeof(id)))
    {
        afficher_message(w, "Sélectionnez d'abord un avion dans la liste.");
        return;
    }

    memset(&c, 0, sizeof(c));
    strcpy(c.idAvion, id);
    c.date     = lire_date(w, "spinJourVol", "spinMoisVol", "spinAnneeVol");
    c.heureDep = lire_spin(w, "spinHeureDep");
    c.minDep   = lire_spin(w, "spinMinDep");
    c.heureArr = lire_spin(w, "spinHeureArr");
    c.minArr   = lire_spin(w, "spinMinArr");
    passagers  = lire_spin(w, "spinPassagersPrevus");

    if (!dateValide(c.date)
        || enMinutes(c.heureArr, c.minArr) <= enMinutes(c.heureDep, c.minDep))
    {
        afficher_message(w, "Erreur : date ou horaires du vol invalides.");
        return;
    }

    r = selectionnerAvion(FICHIER_AVIONS, FICHIER_CRENEAUX, id, c, passagers);

    if (r == 1)
        afficher_message(w, "Avion affecté au vol avec succès.");
    else if (r == 0)
        afficher_message(w, "Erreur : avion introuvable.");
    else if (r == -1)
        afficher_message(w, "Erreur : l'avion n'est pas opérationnel.");
    else if (r == -2)
        afficher_message(w, "Erreur : capacité insuffisante pour les passagers prévus.");
    else
        afficher_message(w, "Erreur : avion déjà occupé sur ce créneau.");
}


void
avions_on_btnRechercher_clicked               (GtkButton       *button,
                                        gpointer         user_data)
{
    GtkWidget *w = GTK_WIDGET(button);
    Avion res[MAX_AVIONS];
    char valeur[40];
    int critere, nb;
    gchar *msg;

    critere = gtk_combo_box_get_active(GTK_COMBO_BOX(lookup_widget(w, "comboCritere")));
    if (critere < 0)
    {
        afficher_message(w, "Choisissez un critère de recherche.");
        return;
    }

    lire_texte(w, "entryRechercheAvion", valeur, sizeof(valeur));
    remplacer_espaces(valeur);

    nb = rechercherParCritere(FICHIER_AVIONS, res, critere, valeur);
    afficher_liste_avions(lookup_widget(w, "treeviewAvions"), res, nb);

    msg = g_strdup_printf("%d avion(s) trouvé(s).", nb);
    afficher_message(w, msg);
    g_free(msg);
}


void
avions_on_checkFiltreDisponibles_toggled      (GtkToggleButton *togglebutton,
                                        gpointer         user_data)
{
    appliquer_filtre(GTK_WIDGET(togglebutton));
}


void
avions_on_btnFiltrer_clicked                  (GtkButton       *button,
                                        gpointer         user_data)
{
    appliquer_filtre(GTK_WIDGET(button));
}


void
avions_on_btnAjouter_clicked                  (GtkButton       *button,
                                        gpointer         user_data)
{
    GtkWidget *w = GTK_WIDGET(button);
    Avion a;
    int r;

    if (!lire_formulaire(w, &a))
    {
        afficher_message(w, "Veuillez remplir tous les champs.");
        return;
    }

    r = ajouterAvion(FICHIER_AVIONS, a);

    if (r == 1)
    {
        afficher_message(w, "Avion ajouté avec succès.");
        rafraichir_liste(w);
    }
    else if (r == 0)
        afficher_message(w, "Erreur : id ou immatriculation déjà utilisé.");
    else if (r == -1)
        afficher_message(w, "Erreur : saisie invalide (dates, année, capacité...).");
    else
        afficher_message(w, "Erreur : fichier plein.");
}


void
avions_on_btnModifier_clicked                 (GtkButton       *button,
                                        gpointer         user_data)
{
    GtkWidget *w = GTK_WIDGET(button);
    Avion a;
    int r;

    if (!lire_formulaire(w, &a))
    {
        afficher_message(w, "Sélectionnez un avion et remplissez tous les champs.");
        return;
    }

    r = modifierAvion(FICHIER_AVIONS, a.id, a);

    if (r == 1)
    {
        afficher_message(w, "Avion modifié avec succès.");
        rafraichir_liste(w);
    }
    else if (r == 0)
        afficher_message(w, "Erreur : avion introuvable (l'id ne peut pas être modifié).");
    else if (r == -1)
        afficher_message(w, "Erreur : saisie invalide (dates, année, capacité...).");
    else
        afficher_message(w, "Erreur : immatriculation déjà utilisée par un autre avion.");
}


void
avions_on_btnSupprimer_clicked                (GtkButton       *button,
                                        gpointer         user_data)
{
    GtkWidget *w = GTK_WIDGET(button);
    GtkWidget *dlg;
    char id[16];
    int rep, r;

    if (!lire_id(w, id, sizeof(id)))
    {
        afficher_message(w, "Sélectionnez d'abord l'avion à supprimer.");
        return;
    }

    dlg = gtk_message_dialog_new(GTK_WINDOW(gtk_widget_get_toplevel(w)),
                                 GTK_DIALOG_MODAL, GTK_MESSAGE_QUESTION,
                                 GTK_BUTTONS_YES_NO,
                                 "Supprimer l'avion %s ?", id);
    rep = gtk_dialog_run(GTK_DIALOG(dlg));
    gtk_widget_destroy(dlg);
    if (rep != GTK_RESPONSE_YES)
        return;

    r = supprimerAvion(FICHIER_AVIONS, id);

    if (r == 1)
    {
        vider_formulaire(w);
        rafraichir_liste(w);
        afficher_message(w, "Avion supprimé avec succès.");
    }
    else
        afficher_message(w, "Erreur : avion introuvable.");
}


void
avions_on_btnAfficher_clicked                 (GtkButton       *button,
                                        gpointer         user_data)
{
    GtkWidget *w = GTK_WIDGET(button);
    Avion tab[MAX_AVIONS];
    int n = chargerAvions(FICHIER_AVIONS, tab, MAX_AVIONS);
    gchar *msg;

    afficher_liste_avions(lookup_widget(w, "treeviewAvions"), tab, n);

    msg = g_strdup_printf("%d avion(s) dans la flotte.", n);
    afficher_message(w, msg);
    g_free(msg);
}


void
avions_on_btnVider_clicked                    (GtkButton       *button,
                                        gpointer         user_data)
{
    GtkWidget *w = GTK_WIDGET(button);
    vider_formulaire(w);
    gtk_tree_selection_unselect_all(
        gtk_tree_view_get_selection(GTK_TREE_VIEW(lookup_widget(w, "treeviewAvions"))));
    afficher_message(w, "");
}


void
avions_on_btnHistorique_clicked               (GtkButton       *button,
                                        gpointer         user_data)
{
    GtkWidget *w = GTK_WIDGET(button);
    GtkWidget *h, *tv;
    char id[16];
    Avion a;
    gchar *txt;
    Date auj = date_du_jour();

    if (!lire_id(w, id, sizeof(id)))
    {
        afficher_message(w, "Sélectionnez d'abord un avion.");
        return;
    }
    a = rechercherAvion(FICHIER_AVIONS, id);
    if (a.id[0] == '\0')
    {
        afficher_message(w, "Erreur : avion introuvable.");
        return;
    }

    h = fond_appliquer (create_HistoriqueAvion ());
    g_object_set_data_full(G_OBJECT(h), "id_avion", g_strdup(id), g_free);

    txt = g_strdup_printf("Avion : %s (%s)", a.id, a.immatriculation);
    gtk_label_set_text(GTK_LABEL(lookup_widget(h, "labelAvionHistorique")), txt);
    g_free(txt);

    ecrire_date(h, "spinJourInter", "spinMoisInter", "spinAnneeInter", auj);

    tv = lookup_widget(h, "treeviewHistorique");
    preparer_liste(tv, TITRES_INTER, 4);

    gtk_widget_show(h);
    avions_on_btnActualiserHistorique_clicked(GTK_BUTTON(lookup_widget(h, "btnActualiserHistorique")), NULL);
}


void
avions_on_btnRetourAdmin_clicked              (GtkButton       *button,
                                        gpointer         user_data)
{
    /* ferme la fenêtre admin (main.c quitte l'application à la fermeture) */
    gtk_widget_destroy(gtk_widget_get_toplevel(GTK_WIDGET(button)));
}


/* ================================================================
 *  Callbacks : fenêtre HistoriqueAvion
 * ================================================================ */

void
avions_on_btnAjouterInter_clicked             (GtkButton       *button,
                                        gpointer         user_data)
{
    GtkWidget *w = GTK_WIDGET(button);
    GtkWidget *h = lookup_widget(w, "HistoriqueAvion");
    const char *id = g_object_get_data(G_OBJECT(h), "id_avion");
    Intervention it;
    gchar *type;
    int r;

    memset(&it, 0, sizeof(it));

    type = gtk_combo_box_get_active_text(GTK_COMBO_BOX(lookup_widget(w, "comboTypeInter")));
    if (id == NULL || type == NULL)
    {
        g_free(type);
        mettre_label(w, "labelMessageHistorique", "Choisissez un type d'intervention.");
        return;
    }

    g_strlcpy(it.idAvion, id, sizeof(it.idAvion));
    g_strlcpy(it.type, type, sizeof(it.type));
    g_free(type);
    remplacer_espaces(it.type);

    it.date  = lire_date(w, "spinJourInter", "spinMoisInter", "spinAnneeInter");
    it.duree = lire_spin(w, "spinDureeInter");
    it.cout  = (float) gtk_spin_button_get_value(GTK_SPIN_BUTTON(lookup_widget(w, "spinCoutInter")));

    r = ajouterIntervention(FICHIER_INTERVENTIONS, it);

    if (r == 1)
    {
        mettre_label(w, "labelMessageHistorique", "Intervention ajoutée avec succès.");
        avions_on_btnActualiserHistorique_clicked(GTK_BUTTON(lookup_widget(w, "btnActualiserHistorique")), NULL);
    }
    else
        mettre_label(w, "labelMessageHistorique", "Erreur : saisie invalide (date, durée ou coût).");
}


void
avions_on_btnSupprimerInter_clicked           (GtkButton       *button,
                                        gpointer         user_data)
{
    GtkWidget *w = GTK_WIDGET(button);
    GtkWidget *h = lookup_widget(w, "HistoriqueAvion");
    const char *id = g_object_get_data(G_OBJECT(h), "id_avion");
    GtkTreeSelection *sel;
    GtkTreeModel *model = NULL;
    GtkTreeIter iter;
    gchar *sdate = NULL, *stype = NULL;
    char type[32];
    Date d;
    int r;

    sel = gtk_tree_view_get_selection(GTK_TREE_VIEW(lookup_widget(w, "treeviewHistorique")));
    if (id == NULL || !gtk_tree_selection_get_selected(sel, &model, &iter))
    {
        mettre_label(w, "labelMessageHistorique", "Sélectionnez d'abord une intervention.");
        return;
    }

    gtk_tree_model_get(model, &iter, 0, &sdate, 1, &stype, -1);
    memset(&d, 0, sizeof(d));
    sscanf(sdate, "%d/%d/%d", &d.jour, &d.mois, &d.annee);
    g_strlcpy(type, stype, sizeof(type));
    g_free(sdate);
    g_free(stype);
    remplacer_espaces(type);

    r = supprimerIntervention(FICHIER_INTERVENTIONS, (char *) id, d, type);

    if (r == 1)
    {
        mettre_label(w, "labelMessageHistorique", "Intervention supprimée.");
        avions_on_btnActualiserHistorique_clicked(GTK_BUTTON(lookup_widget(w, "btnActualiserHistorique")), NULL);
    }
    else
        mettre_label(w, "labelMessageHistorique", "Erreur : intervention introuvable.");
}


void
avions_on_btnActualiserHistorique_clicked     (GtkButton       *button,
                                        gpointer         user_data)
{
    GtkWidget *w = GTK_WIDGET(button);
    GtkWidget *h = lookup_widget(w, "HistoriqueAvion");
    const char *id = g_object_get_data(G_OBJECT(h), "id_avion");
    Intervention tab[MAX_INTERVENTIONS];
    GtkListStore *store;
    GtkTreeIter it;
    int n, i;
    gchar *txt;

    if (id == NULL)
        return;

    n = historiqueAvion(FICHIER_INTERVENTIONS, (char *) id, tab);
    store = preparer_liste(lookup_widget(w, "treeviewHistorique"), TITRES_INTER, 4);

    for (i = 0; i < n; i++)
    {
        char sdate[16], stype[40], sdur[16], scout[24];

        g_snprintf(sdate, sizeof(sdate), "%02d/%02d/%04d",
                   tab[i].date.jour, tab[i].date.mois, tab[i].date.annee);
        copie_affichage(stype, sizeof(stype), tab[i].type);
        g_snprintf(sdur, sizeof(sdur), "%d", tab[i].duree);
        g_snprintf(scout, sizeof(scout), "%.2f", tab[i].cout);

        gtk_list_store_append(store, &it);
        gtk_list_store_set(store, &it, 0, sdate, 1, stype, 2, sdur, 3, scout, -1);
    }

    txt = g_strdup_printf("<b>Total : %d intervention(s) — %d h — %.2f DT</b>",
                          n, totalDuree(tab, n), totalCout(tab, n));
    gtk_label_set_markup(GTK_LABEL(lookup_widget(w, "labelTotalInter")), txt);
    g_free(txt);
}


void
avions_on_btnFermerHistorique_clicked         (GtkButton       *button,
                                        gpointer         user_data)
{
    gtk_widget_destroy(gtk_widget_get_toplevel(GTK_WIDGET(button)));
}


/* ================================================================
 *  Callbacks : fenêtre AvionEnMaintenance
 * ================================================================ */

void
avions_on_btnOkMaintenance_clicked            (GtkButton       *button,
                                        gpointer         user_data)
{
    gtk_widget_destroy(gtk_widget_get_toplevel(GTK_WIDGET(button)));
}


/* ================================================================
 *  Callbacks : fenêtre ConsultationAvion
 * ================================================================ */

void
avions_on_btnRechercherPN_clicked             (GtkButton       *button,
                                        gpointer         user_data)
{
    GtkWidget *w = GTK_WIDGET(button);
    Avion res[MAX_AVIONS];
    char valeur[40];
    int critere, nb;
    gchar *msg;

    critere = gtk_combo_box_get_active(GTK_COMBO_BOX(lookup_widget(w, "comboCriterePN")));
    if (critere < 0)
    {
        mettre_label(w, "labelMessagePN", "Choisissez un critère de recherche.");
        return;
    }

    lire_texte(w, "entryRecherchePN", valeur, sizeof(valeur));
    remplacer_espaces(valeur);

    nb = rechercherParCritere(FICHIER_AVIONS, res, critere, valeur);
    afficher_liste_pn(lookup_widget(w, "treeviewAvionsPN"), res, nb);

    msg = g_strdup_printf("%d avion(s) trouvé(s).", nb);
    mettre_label(w, "labelMessagePN", msg);
    g_free(msg);
}


void
avions_on_btnAfficherDetailsPN_clicked        (GtkButton       *button,
                                        gpointer         user_data)
{
    GtkWidget *w = GTK_WIDGET(button);
    char id[16], txt[40];
    Avion a;

    if (!id_selectionne(lookup_widget(w, "treeviewAvionsPN"), id, sizeof(id)))
    {
        mettre_label(w, "labelMessagePN", "Sélectionnez d'abord un avion dans la liste.");
        return;
    }

    a = rechercherAvion(FICHIER_AVIONS, id);
    if (a.id[0] == '\0')
    {
        mettre_label(w, "labelMessagePN", "Erreur : avion introuvable.");
        return;
    }

    copie_affichage(txt, sizeof(txt), a.immatriculation);
    mettre_label(w, "labelValImmat", txt);
    copie_affichage(txt, sizeof(txt), a.modele);
    mettre_label(w, "labelValModele", txt);
    copie_affichage(txt, sizeof(txt), a.constructeur);
    mettre_label(w, "labelValConstructeur", txt);
    g_snprintf(txt, sizeof(txt), "%d", a.capaciteMax);
    mettre_label(w, "labelValCapacite", txt);
    g_snprintf(txt, sizeof(txt), "%d", calculerPlacesDispo(a));
    mettre_label(w, "labelValPlacesDispo", txt);
    copie_affichage(txt, sizeof(txt), a.etat);
    mettre_label(w, "labelValEtat", txt);
    mettre_label(w, "labelMessagePN", "");
}


void
avions_on_btnFermerPN_clicked                 (GtkButton       *button,
                                        gpointer         user_data)
{
    gtk_widget_destroy(gtk_widget_get_toplevel(GTK_WIDGET(button)));
}
