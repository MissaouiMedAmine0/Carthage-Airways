
#ifdef HAVE_CONFIG_H
#  include <config.h>
#endif

#include <gtk/gtk.h>
#include <stdio.h>

#include "callbacks.h"
#include "interface.h"
#include "support.h"
#include "personnel.h"

#include <stdlib.h>
#include <string.h>
static char matriculeOriginal[TAILLE_CHAMP] = "";
static int critereTri = 0;
static int ordreTri = 1;
/* Comparer deux personnels */
static int comparerPersonnel(const void *a, const void *b)
{
    const Personnel *p1 = (const Personnel *)a;
    const Personnel *p2 = (const Personnel *)b;

    int resultat = 0;

    switch (critereTri)
    {
        case 0: /* Matricule */
            resultat = strcmp(p1->champs[0], p2->champs[0]);
            break;

        case 1: /* Nom */
            resultat = strcmp(p1->champs[2], p2->champs[2]);
            break;

        case 2: /* Prenom */
            resultat = strcmp(p1->champs[3], p2->champs[3]);
            break;

        case 3: /* Fonction */
            resultat = strcmp(p1->champs[6], p2->champs[6]);
            break;

        case 4: /* Experience */
            resultat = atoi(p1->champs[11]) - atoi(p2->champs[11]);
            break;
    }

    return ordreTri * resultat;
}

/* Lire le contenu d'un GtkEntry */
static void lireEntry(GtkWidget *widget, char destination[])
{
    snprintf(destination, TAILLE_CHAMP, "%s",
             gtk_entry_get_text(GTK_ENTRY(widget)));
}


/* Afficher les personnels dans le tableau */
static void afficherPersonnel(GtkWidget *treeview)
{
    static const char *titres[NB_CHAMPS] = {
        "Matricule", "CIN", "Nom", "Prenom",
        "Date de naissance", "Sexe", "Fonction",
        "Base d'attache", "Telephone", "Email",
        "Disponibilite", "Experience", "Membre",
        "Licence", "Expiration", "Login"
    };

    Personnel tab[1000];
    GtkListStore *store;
    GtkTreeIter iter;
    int n, i, j;

    store = gtk_list_store_new(
        NB_CHAMPS,
        G_TYPE_STRING, G_TYPE_STRING,
        G_TYPE_STRING, G_TYPE_STRING,
        G_TYPE_STRING, G_TYPE_STRING,
        G_TYPE_STRING, G_TYPE_STRING,
        G_TYPE_STRING, G_TYPE_STRING,
        G_TYPE_STRING, G_TYPE_STRING,
        G_TYPE_STRING, G_TYPE_STRING,
        G_TYPE_STRING, G_TYPE_STRING
    );

    /* Vérifier si les colonnes existent déjà */
    if (gtk_tree_view_get_column(GTK_TREE_VIEW(treeview), 0) == NULL)
    {
        for (i = 0; i < NB_CHAMPS; i++)
        {
            GtkCellRenderer *renderer;
            GtkTreeViewColumn *column;

            renderer = gtk_cell_renderer_text_new();

            column = gtk_tree_view_column_new_with_attributes(
                titres[i], renderer, "text", i, NULL
            );

            gtk_tree_view_append_column(
                GTK_TREE_VIEW(treeview), column
            );
        }
    }

    /* Charger les données du fichier */
    n = chargerPersonnel(tab, 1000);
    if (n > 1)
    qsort(tab, n, sizeof(Personnel), comparerPersonnel);

    for (i = 0; i < n; i++)
    {
        gtk_list_store_append(store, &iter);

        for (j = 0; j < NB_CHAMPS; j++)
        {
            gtk_list_store_set(store, &iter,
                               j, tab[i].champs[j], -1);
        }
    }

    gtk_tree_view_set_model(GTK_TREE_VIEW(treeview),
                            GTK_TREE_MODEL(store));

    g_object_unref(store);
}


/* Modifier un personnel */
void
on_BIbuttonModifier_clicked(GtkButton *button,
                            gpointer user_data)
{
    Personnel p = {0};
    GtkWidget *w;
    GtkWidget *treeview;
    gchar *texte;
    GtkWidget *dialog;
    int resultat;

    /* Verifier qu'un personnel est selectionne */
    if (matriculeOriginal[0] == '\0')
    {
        dialog = gtk_message_dialog_new(
            GTK_WINDOW(lookup_widget(GTK_WIDGET(button),
                                     "BIwindowPersonnelNavigant")),
            GTK_DIALOG_MODAL,
            GTK_MESSAGE_WARNING,
            GTK_BUTTONS_OK,
            "Veuillez selectionner un personnel dans le tableau."
        );

        gtk_dialog_run(GTK_DIALOG(dialog));
        gtk_widget_destroy(dialog);
        return;
    }

    /* Recuperer les informations personnelles */
    lireEntry(lookup_widget(GTK_WIDGET(button), "BIentryMatricule"),
              p.champs[0]);

    lireEntry(lookup_widget(GTK_WIDGET(button), "BIentryCin"),
              p.champs[1]);

    lireEntry(lookup_widget(GTK_WIDGET(button), "BIentryNom"),
              p.champs[2]);

    lireEntry(lookup_widget(GTK_WIDGET(button), "BIentryPrenom"),
              p.champs[3]);

    snprintf(p.champs[4], TAILLE_CHAMP, "%02d/%02d/%04d",
        gtk_spin_button_get_value_as_int(GTK_SPIN_BUTTON(
            lookup_widget(GTK_WIDGET(button), "BIspinJour"))),
        gtk_spin_button_get_value_as_int(GTK_SPIN_BUTTON(
            lookup_widget(GTK_WIDGET(button), "BIspinMois"))),
        gtk_spin_button_get_value_as_int(GTK_SPIN_BUTTON(
            lookup_widget(GTK_WIDGET(button), "BIspinAnnee"))));

    w = lookup_widget(GTK_WIDGET(button), "BIradioHomme");

    snprintf(p.champs[5], TAILLE_CHAMP, "%s",
        gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(w))
        ? "Homme" : "Femme");

    /* Fonction */
    w = lookup_widget(GTK_WIDGET(button), "BIcomboFonction");
    texte = gtk_combo_box_get_active_text(GTK_COMBO_BOX(w));

    if (texte != NULL)
    {
        snprintf(p.champs[6], TAILLE_CHAMP, "%s", texte);
        g_free(texte);
    }

    /* Base */
    w = lookup_widget(GTK_WIDGET(button), "BIcomboBase");
    texte = gtk_combo_box_get_active_text(GTK_COMBO_BOX(w));

    if (texte != NULL)
    {
        snprintf(p.champs[7], TAILLE_CHAMP, "%s", texte);
        g_free(texte);
    }

    lireEntry(lookup_widget(GTK_WIDGET(button), "BIentryTelephone"),
              p.champs[8]);

    lireEntry(lookup_widget(GTK_WIDGET(button), "BIentryEmail"),
              p.champs[9]);

    w = lookup_widget(GTK_WIDGET(button), "BIradioDisponible");

    snprintf(p.champs[10], TAILLE_CHAMP, "%s",
        gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(w))
        ? "Disponible" : "Non disponible");

    w = lookup_widget(GTK_WIDGET(button), "BIspinExperience");

    snprintf(p.champs[11], TAILLE_CHAMP, "%d",
        gtk_spin_button_get_value_as_int(GTK_SPIN_BUTTON(w)));

    w = lookup_widget(GTK_WIDGET(button), "BIcheckbuttonOui");

    snprintf(p.champs[12], TAILLE_CHAMP, "%s",
        gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(w))
        ? "Oui" : "Non");

    lireEntry(lookup_widget(GTK_WIDGET(button), "BIentryLicenceType"),
              p.champs[13]);

    snprintf(p.champs[14], TAILLE_CHAMP, "%02d/%02d/%04d",
        gtk_spin_button_get_value_as_int(GTK_SPIN_BUTTON(
            lookup_widget(GTK_WIDGET(button), "BIspinLicenceJour"))),
        gtk_spin_button_get_value_as_int(GTK_SPIN_BUTTON(
            lookup_widget(GTK_WIDGET(button), "BIspinLicenceMois"))),
        gtk_spin_button_get_value_as_int(GTK_SPIN_BUTTON(
            lookup_widget(GTK_WIDGET(button), "BIspinLicenceAnnee"))));

    lireEntry(lookup_widget(GTK_WIDGET(button), "BIentryLogin"),
              p.champs[15]);

    /* Modifier dans le fichier */
    resultat = modifierPersonnel(matriculeOriginal, p);

    if (resultat)
    {
        dialog = gtk_message_dialog_new(
            GTK_WINDOW(lookup_widget(GTK_WIDGET(button),
                                     "BIwindowPersonnelNavigant")),
            GTK_DIALOG_MODAL,
            GTK_MESSAGE_INFO,
            GTK_BUTTONS_OK,
            "Modification effectuee avec succes."
        );

        treeview = lookup_widget(GTK_WIDGET(button),
                                 "BItreeviewPersonnel");

        afficherPersonnel(treeview);

        matriculeOriginal[0] = '\0';
    }
    else
    {
        dialog = gtk_message_dialog_new(
            GTK_WINDOW(lookup_widget(GTK_WIDGET(button),
                                     "BIwindowPersonnelNavigant")),
            GTK_DIALOG_MODAL,
            GTK_MESSAGE_ERROR,
            GTK_BUTTONS_OK,
            "Erreur lors de la modification."
        );
    }

    gtk_dialog_run(GTK_DIALOG(dialog));
    gtk_widget_destroy(dialog);
}

/* Supprimer un personnel */
void
on_BIbuttonSupprimer_clicked(GtkButton *button,
                             gpointer user_data)
{
    GtkWidget *treeview;
    GtkTreeSelection *selection;
    GtkTreeModel *model;
    GtkTreeIter iter;
    GtkWidget *dialog;
    gchar *matricule;
    gint reponse;
    int resultat;

    /* Recuperer le tableau */
    treeview = lookup_widget(GTK_WIDGET(button),
                             "BItreeviewPersonnel");

    /* Recuperer la selection */
    selection = gtk_tree_view_get_selection(
        GTK_TREE_VIEW(treeview)
    );

    /* Verifier qu'une ligne est selectionnee */
    if (!gtk_tree_selection_get_selected(selection, &model, &iter))
    {
        dialog = gtk_message_dialog_new(
            GTK_WINDOW(lookup_widget(GTK_WIDGET(button),
                                     "BIwindowPersonnelNavigant")),
            GTK_DIALOG_MODAL,
            GTK_MESSAGE_WARNING,
            GTK_BUTTONS_OK,
            "Veuillez selectionner un personnel a supprimer."
        );

        gtk_dialog_run(GTK_DIALOG(dialog));
        gtk_widget_destroy(dialog);
        return;
    }

    /* Recuperer le matricule de la ligne selectionnee */
    gtk_tree_model_get(model, &iter, 0, &matricule, -1);

    /* Demander confirmation */
    dialog = gtk_message_dialog_new(
        GTK_WINDOW(lookup_widget(GTK_WIDGET(button),
                                 "BIwindowPersonnelNavigant")),
        GTK_DIALOG_MODAL,
        GTK_MESSAGE_QUESTION,
        GTK_BUTTONS_YES_NO,
        "Voulez-vous vraiment supprimer le personnel %s ?",
        matricule
    );

    reponse = gtk_dialog_run(GTK_DIALOG(dialog));
    gtk_widget_destroy(dialog);

    if (reponse != GTK_RESPONSE_YES)
    {
        g_free(matricule);
        return;
    }

    /* Supprimer le personnel du fichier */
    resultat = supprimerPersonnel(matricule);

    g_free(matricule);

    if (resultat == 1)
    {
        dialog = gtk_message_dialog_new(
            GTK_WINDOW(lookup_widget(GTK_WIDGET(button),
                                     "BIwindowPersonnelNavigant")),
            GTK_DIALOG_MODAL,
            GTK_MESSAGE_INFO,
            GTK_BUTTONS_OK,
            "Personnel supprime avec succes."
        );

        /* Actualiser le tableau */
        afficherPersonnel(treeview);
    }
    else
    {
        dialog = gtk_message_dialog_new(
            GTK_WINDOW(lookup_widget(GTK_WIDGET(button),
                                     "BIwindowPersonnelNavigant")),
            GTK_DIALOG_MODAL,
            GTK_MESSAGE_ERROR,
            GTK_BUTTONS_OK,
            "Erreur lors de la suppression du personnel."
        );
    }

    gtk_dialog_run(GTK_DIALOG(dialog));
    gtk_widget_destroy(dialog);
}


/* Rechercher un personnel */
/* Rechercher un personnel par matricule */
void
on_BIbuttonRechercher_clicked(GtkButton *button,
                              gpointer user_data)
{
    Personnel tab[1000];
    int n, i, j;
    int trouve = 0;

    GtkWidget *entry;
    GtkWidget *treeview;
    GtkWidget *dialog;

    GtkListStore *store;
    GtkTreeIter iter;

    char matricule[TAILLE_CHAMP];

    /* Recuperer le matricule saisi */
    entry = lookup_widget(GTK_WIDGET(button), "BIentryMatricule");

    snprintf(matricule, TAILLE_CHAMP, "%s",
             gtk_entry_get_text(GTK_ENTRY(entry)));

    /* Verifier que le matricule n'est pas vide */
    if (matricule[0] == '\0')
    {
        dialog = gtk_message_dialog_new(
            GTK_WINDOW(lookup_widget(GTK_WIDGET(button),
                                     "BIwindowPersonnelNavigant")),
            GTK_DIALOG_MODAL,
            GTK_MESSAGE_WARNING,
            GTK_BUTTONS_OK,
            "Veuillez saisir un matricule."
        );

        gtk_dialog_run(GTK_DIALOG(dialog));
        gtk_widget_destroy(dialog);
        return;
    }

    /* Charger les personnels */
    n = chargerPersonnel(tab, 1000);

    /* Creer un tableau de resultats */
    store = gtk_list_store_new(
        NB_CHAMPS,
        G_TYPE_STRING, G_TYPE_STRING,
        G_TYPE_STRING, G_TYPE_STRING,
        G_TYPE_STRING, G_TYPE_STRING,
        G_TYPE_STRING, G_TYPE_STRING,
        G_TYPE_STRING, G_TYPE_STRING,
        G_TYPE_STRING, G_TYPE_STRING,
        G_TYPE_STRING, G_TYPE_STRING,
        G_TYPE_STRING, G_TYPE_STRING
    );

    /* Rechercher le matricule */
    for (i = 0; i < n; i++)
    {
        if (strcmp(tab[i].champs[0], matricule) == 0)
        {
            gtk_list_store_append(store, &iter);

            for (j = 0; j < NB_CHAMPS; j++)
            {
                gtk_list_store_set(store, &iter,
                                   j, tab[i].champs[j], -1);
            }

            trouve = 1;
            break;
        }
    }

    /* Afficher le resultat dans le tableau */
    treeview = lookup_widget(GTK_WIDGET(button),
                             "BItreeviewPersonnel");

    gtk_tree_view_set_model(GTK_TREE_VIEW(treeview),
                            GTK_TREE_MODEL(store));

    g_object_unref(store);

    /* Afficher un message si aucun resultat */
    if (!trouve)
    {
        dialog = gtk_message_dialog_new(
            GTK_WINDOW(lookup_widget(GTK_WIDGET(button),
                                     "BIwindowPersonnelNavigant")),
            GTK_DIALOG_MODAL,
            GTK_MESSAGE_INFO,
            GTK_BUTTONS_OK,
            "Aucun personnel trouve avec ce matricule."
        );

        gtk_dialog_run(GTK_DIALOG(dialog));
        gtk_widget_destroy(dialog);
    }
}


/* Afficher tout le personnel */
void
on_BIbuttonAfficherTout_clicked(GtkButton *button,
                                gpointer user_data)
{
    GtkWidget *treeview;

    treeview = lookup_widget(GTK_WIDGET(button),
                             "BItreeviewPersonnel");

    afficherPersonnel(treeview);
}


/* Sélectionner une ligne du tableau */
void
on_BItreeviewPersonnel_row_activated(GtkTreeView *treeview,
                                     GtkTreePath *path,
                                     GtkTreeViewColumn *column,
                                     gpointer user_data)
{
    GtkTreeModel *model;
    GtkTreeIter iter;
    GtkWidget *w;
    gchar *valeur[NB_CHAMPS] = {NULL};
    int i;

    model = gtk_tree_view_get_model(treeview);

    if (!gtk_tree_model_get_iter(model, &iter, path))
        return;

    /* Recuperer les informations de la ligne */
    for (i = 0; i < NB_CHAMPS; i++)
        gtk_tree_model_get(model, &iter, i, &valeur[i], -1);

    /* Garder le matricule original */
    snprintf(matriculeOriginal, TAILLE_CHAMP, "%s", valeur[0]);

    /* Informations personnelles */
    const char *entries[] = {
        "BIentryMatricule", "BIentryCin",
        "BIentryNom", "BIentryPrenom"
    };

    for (i = 0; i < 4; i++)
    {
        w = lookup_widget(GTK_WIDGET(treeview), entries[i]);
        gtk_entry_set_text(GTK_ENTRY(w), valeur[i]);
    }

    /* Date de naissance */
    {
        int jour, mois, annee;

        sscanf(valeur[4], "%d/%d/%d", &jour, &mois, &annee);

        gtk_spin_button_set_value(GTK_SPIN_BUTTON(
            lookup_widget(GTK_WIDGET(treeview), "BIspinJour")), jour);

        gtk_spin_button_set_value(GTK_SPIN_BUTTON(
            lookup_widget(GTK_WIDGET(treeview), "BIspinMois")), mois);

        gtk_spin_button_set_value(GTK_SPIN_BUTTON(
            lookup_widget(GTK_WIDGET(treeview), "BIspinAnnee")), annee);
    }

    /* Sexe */
    w = lookup_widget(GTK_WIDGET(treeview), "BIradioHomme");
    gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(w),
                                 strcmp(valeur[5], "Homme") == 0);

    w = lookup_widget(GTK_WIDGET(treeview), "BIradioFemme");
    gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(w),
                                 strcmp(valeur[5], "Femme") == 0);

    /* Fonction et base */
    const char *combos[] = {"BIcomboFonction", "BIcomboBase"};

    for (i = 0; i < 2; i++)
    {
        w = lookup_widget(GTK_WIDGET(treeview), combos[i]);

        gtk_combo_box_set_active(
            GTK_COMBO_BOX(w),
            i == 0 ? 
            (strcmp(valeur[6], "Pilote") == 0 ? 0 :
             strcmp(valeur[6], "Copilote") == 0 ? 1 :
             strcmp(valeur[6], "Hôtesse") == 0 ? 2 : 3) :
            (strcmp(valeur[7], "Tunis") == 0 ? 0 :
             strcmp(valeur[7], "Sfax") == 0 ? 1 :
             strcmp(valeur[7], "Djerba") == 0 ? 2 :
             strcmp(valeur[7], "Monastir") == 0 ? 3 : 4)
        );
    }

    /* Telephone et email */
    w = lookup_widget(GTK_WIDGET(treeview), "BIentryTelephone");
    gtk_entry_set_text(GTK_ENTRY(w), valeur[8]);

    w = lookup_widget(GTK_WIDGET(treeview), "BIentryEmail");
    gtk_entry_set_text(GTK_ENTRY(w), valeur[9]);

    /* Disponibilite */
    w = lookup_widget(GTK_WIDGET(treeview), "BIradioDisponible");
    gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(w),
                                 strcmp(valeur[10], "Disponible") == 0);

    w = lookup_widget(GTK_WIDGET(treeview), "BIradioNonDisponible");
    gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(w),
                                 strcmp(valeur[10], "Non disponible") == 0);

    /* Experience */
    gtk_spin_button_set_value(GTK_SPIN_BUTTON(
        lookup_widget(GTK_WIDGET(treeview), "BIspinExperience")),
        atoi(valeur[11]));

    /* Membre */
    w = lookup_widget(GTK_WIDGET(treeview), "BIcheckbuttonOui");
    gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(w),
                                 strcmp(valeur[12], "Oui") == 0);

    w = lookup_widget(GTK_WIDGET(treeview), "BIcheckbuttonNon");
    gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(w),
                                 strcmp(valeur[12], "Non") == 0);

    /* Licence */
    w = lookup_widget(GTK_WIDGET(treeview), "BIentryLicenceType");
    gtk_entry_set_text(GTK_ENTRY(w), valeur[13]);

    {
        int jour, mois, annee;

        sscanf(valeur[14], "%d/%d/%d", &jour, &mois, &annee);

        gtk_spin_button_set_value(GTK_SPIN_BUTTON(
            lookup_widget(GTK_WIDGET(treeview), "BIspinLicenceJour")), jour);

        gtk_spin_button_set_value(GTK_SPIN_BUTTON(
            lookup_widget(GTK_WIDGET(treeview), "BIspinLicenceMois")), mois);

        gtk_spin_button_set_value(GTK_SPIN_BUTTON(
            lookup_widget(GTK_WIDGET(treeview), "BIspinLicenceAnnee")), annee);
    }

    /* Login */
    w = lookup_widget(GTK_WIDGET(treeview), "BIentryLogin");
    gtk_entry_set_text(GTK_ENTRY(w), valeur[15]);

    /* Liberer la memoire */
    for (i = 0; i < NB_CHAMPS; i++)
        g_free(valeur[i]);
}


/* Trier le personnel */
void
on_BIcomboTri_changed(GtkComboBox *combobox,
                      gpointer user_data)
{
    critereTri = gtk_combo_box_get_active(combobox);

    if (critereTri >= 0)
    {
        GtkWidget *treeview;

        treeview = lookup_widget(GTK_WIDGET(combobox),
                                 "BItreeviewPersonnel");

        afficherPersonnel(treeview);
    }
}


void
on_BIradioCroissant_toggled(GtkToggleButton *togglebutton,
                            gpointer user_data)
{
    if (gtk_toggle_button_get_active(togglebutton))
    {
        ordreTri = 1;

        GtkWidget *treeview;

        treeview = lookup_widget(GTK_WIDGET(togglebutton),
                                 "BItreeviewPersonnel");

        afficherPersonnel(treeview);
    }
}


void
on_BIradioDecroissant_toggled(GtkToggleButton *togglebutton,
                              gpointer user_data)
{
    if (gtk_toggle_button_get_active(togglebutton))
    {
        ordreTri = -1;

        GtkWidget *treeview;

        treeview = lookup_widget(GTK_WIDGET(togglebutton),
                                 "BItreeviewPersonnel");

        afficherPersonnel(treeview);
    }
}


/* Ajouter un personnel */
void
on_BIbuttonAjouter_clicked(GtkButton *button,
                           gpointer user_data)
{
    Personnel p = {0};
    GtkWidget *w;
    GtkWidget *treeview;
    gchar *texte;

    /* Informations personnelles */

    lireEntry(lookup_widget(GTK_WIDGET(button), "BIentryMatricule"),
              p.champs[0]);

    lireEntry(lookup_widget(GTK_WIDGET(button), "BIentryCin"),
              p.champs[1]);

    lireEntry(lookup_widget(GTK_WIDGET(button), "BIentryNom"),
              p.champs[2]);

    lireEntry(lookup_widget(GTK_WIDGET(button), "BIentryPrenom"),
              p.champs[3]);

    snprintf(p.champs[4], TAILLE_CHAMP, "%02d/%02d/%04d",
        gtk_spin_button_get_value_as_int(GTK_SPIN_BUTTON(
            lookup_widget(GTK_WIDGET(button), "BIspinJour"))),
        gtk_spin_button_get_value_as_int(GTK_SPIN_BUTTON(
            lookup_widget(GTK_WIDGET(button), "BIspinMois"))),
        gtk_spin_button_get_value_as_int(GTK_SPIN_BUTTON(
            lookup_widget(GTK_WIDGET(button), "BIspinAnnee"))));

    w = lookup_widget(GTK_WIDGET(button), "BIradioHomme");

    snprintf(p.champs[5], TAILLE_CHAMP, "%s",
        gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(w))
        ? "Homme" : "Femme");

    /* Informations professionnelles */

    w = lookup_widget(GTK_WIDGET(button), "BIcomboFonction");
    texte = gtk_combo_box_get_active_text(GTK_COMBO_BOX(w));

    if (texte != NULL)
    {
        snprintf(p.champs[6], TAILLE_CHAMP, "%s", texte);
        g_free(texte);
    }

    w = lookup_widget(GTK_WIDGET(button), "BIcomboBase");
    texte = gtk_combo_box_get_active_text(GTK_COMBO_BOX(w));

    if (texte != NULL)
    {
        snprintf(p.champs[7], TAILLE_CHAMP, "%s", texte);
        g_free(texte);
    }

    lireEntry(lookup_widget(GTK_WIDGET(button), "BIentryTelephone"),
              p.champs[8]);

    lireEntry(lookup_widget(GTK_WIDGET(button), "BIentryEmail"),
              p.champs[9]);

    w = lookup_widget(GTK_WIDGET(button), "BIradioDisponible");

    snprintf(p.champs[10], TAILLE_CHAMP, "%s",
        gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(w))
        ? "Disponible" : "Non disponible");

    w = lookup_widget(GTK_WIDGET(button), "BIspinExperience");

    snprintf(p.champs[11], TAILLE_CHAMP, "%d",
        gtk_spin_button_get_value_as_int(GTK_SPIN_BUTTON(w)));

    /* Licence et authentification */

    w = lookup_widget(GTK_WIDGET(button), "BIcheckbuttonOui");

    snprintf(p.champs[12], TAILLE_CHAMP, "%s",
        gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(w))
        ? "Oui" : "Non");

    lireEntry(lookup_widget(GTK_WIDGET(button), "BIentryLicenceType"),
              p.champs[13]);

    snprintf(p.champs[14], TAILLE_CHAMP, "%02d/%02d/%04d",
        gtk_spin_button_get_value_as_int(GTK_SPIN_BUTTON(
            lookup_widget(GTK_WIDGET(button), "BIspinLicenceJour"))),
        gtk_spin_button_get_value_as_int(GTK_SPIN_BUTTON(
            lookup_widget(GTK_WIDGET(button), "BIspinLicenceMois"))),
        gtk_spin_button_get_value_as_int(GTK_SPIN_BUTTON(
            lookup_widget(GTK_WIDGET(button), "BIspinLicenceAnnee"))));

    lireEntry(lookup_widget(GTK_WIDGET(button), "BIentryLogin"),
              p.champs[15]);

    /* Verification des champs obligatoires */

    if (p.champs[0][0] == '\0' ||
        p.champs[1][0] == '\0' ||
        p.champs[2][0] == '\0' ||
        p.champs[3][0] == '\0' ||
        p.champs[6][0] == '\0' ||
        p.champs[7][0] == '\0')
    {
        GtkWidget *dialog;

        dialog = gtk_message_dialog_new(
            GTK_WINDOW(lookup_widget(GTK_WIDGET(button),
                                     "BIwindowPersonnelNavigant")),
            GTK_DIALOG_MODAL,
            GTK_MESSAGE_WARNING,
            GTK_BUTTONS_OK,
            "Veuillez remplir les champs obligatoires."
        );

        gtk_dialog_run(GTK_DIALOG(dialog));
        gtk_widget_destroy(dialog);
        return;
    }

    /* Enregistrement */

    if (!ajouterPersonnel(p))
    {
        GtkWidget *dialog;

        dialog = gtk_message_dialog_new(
            GTK_WINDOW(lookup_widget(GTK_WIDGET(button),
                                     "BIwindowPersonnelNavigant")),
            GTK_DIALOG_MODAL,
            GTK_MESSAGE_ERROR,
            GTK_BUTTONS_OK,
            "Erreur d'enregistrement du personnel."
        );

        gtk_dialog_run(GTK_DIALOG(dialog));
        gtk_widget_destroy(dialog);
        return;
    }

    /* Actualisation du tableau */

    treeview = lookup_widget(GTK_WIDGET(button),
                             "BItreeviewPersonnel");

    afficherPersonnel(treeview);
      /* Vider les champs de texte */

    {
        const char *entries[] = {
            "BIentryMatricule", "BIentryCin", "BIentryNom",
            "BIentryPrenom", "BIentryTelephone", "BIentryEmail",
            "BIentryLicenceType", "BIentryLogin"
        };

        int i;

        for (i = 0; i < 8; i++)
        {
            w = lookup_widget(GTK_WIDGET(button), entries[i]);
            gtk_entry_set_text(GTK_ENTRY(w), "");
        }
    }

    gtk_widget_grab_focus(
        lookup_widget(GTK_WIDGET(button), "BIentryMatricule")
    );
}


/* Actualiser les statistiques */

void
on_BIbuttonStatActualiser_clicked(GtkButton *button,
                                  gpointer user_data)
{
    Personnel tab[1000];
    int n, i;

    int nbPilote = 0;
    int nbCopilote = 0;
    int nbHotesse = 0;
    int nbSteward = 0;
    int nbTunis = 0;
int nbSfax = 0;
int nbDjerba = 0;
int nbMonastir = 0;
int nbTozeur = 0;

int exp0a5 = 0;
int exp6a10 = 0;
int exp11a15 = 0;
int expPlus15 = 0;

    char nombre[20];

    GtkListStore *store;
    GtkTreeIter iter;
    GtkWidget *treeview;
    
    GtkListStore *storeBase;
    GtkTreeIter iterBase;
    GtkWidget *treeviewBase;
    
    GtkListStore *storeHeures;
    GtkTreeIter iterHeures;
    GtkWidget *treeviewHeures;

    /* Charger les personnels */
    n = chargerPersonnel(tab, 1000);

    /* Calculer le nombre de personnes par fonction */
    for (i = 0; i < n; i++)
    {
        if (strcmp(tab[i].champs[6], "Pilote") == 0)
            nbPilote++;

        else if (strcmp(tab[i].champs[6], "Copilote") == 0)
            nbCopilote++;

        else if (strcmp(tab[i].champs[6], "Hôtesse") == 0)
            nbHotesse++;

        else if (strcmp(tab[i].champs[6], "Steward") == 0)
            nbSteward++;
            
        

/* Compter les personnels par base */
if (strcmp(tab[i].champs[7], "Tunis") == 0)
    nbTunis++;

else if (strcmp(tab[i].champs[7], "Sfax") == 0)
    nbSfax++;

else if (strcmp(tab[i].champs[7], "Djerba") == 0)
    nbDjerba++;

else if (strcmp(tab[i].champs[7], "Monastir") == 0)
    nbMonastir++;

else if (strcmp(tab[i].champs[7], "Tozeur") == 0)
    nbTozeur++;   
    
    /* Compter les personnels selon leur expérience */
int experience = atoi(tab[i].champs[11]);

if (experience <= 5)
    exp0a5++;

else if (experience <= 10)
    exp6a10++;

else if (experience <= 15)
    exp11a15++;

else
    expPlus15++; 
    }

    /* Créer le modèle du tableau */
    store = gtk_list_store_new(2, G_TYPE_STRING, G_TYPE_STRING);

    /* Ajouter les statistiques */

    sprintf(nombre, "%d", nbPilote);
    gtk_list_store_append(store, &iter);
    gtk_list_store_set(store, &iter,
                       0, "Pilote", 1, nombre, -1);

    sprintf(nombre, "%d", nbCopilote);
    gtk_list_store_append(store, &iter);
    gtk_list_store_set(store, &iter,
                       0, "Copilote", 1, nombre, -1);

    sprintf(nombre, "%d", nbHotesse);
    gtk_list_store_append(store, &iter);
    gtk_list_store_set(store, &iter,
                       0, "Hôtesse", 1, nombre, -1);

    sprintf(nombre, "%d", nbSteward);
    gtk_list_store_append(store, &iter);
    gtk_list_store_set(store, &iter,
                       0, "Steward", 1, nombre, -1);

    /* Récupérer le tableau */
    treeview = lookup_widget(GTK_WIDGET(button),
                             "BItreeviewStatFonction");

    /* Créer les colonnes si elles n'existent pas */
    if (gtk_tree_view_get_column(GTK_TREE_VIEW(treeview), 0) == NULL)
    {
        GtkCellRenderer *renderer;
        GtkTreeViewColumn *column;

        renderer = gtk_cell_renderer_text_new();
        column = gtk_tree_view_column_new_with_attributes(
            "Fonction", renderer, "text", 0, NULL);
        gtk_tree_view_append_column(GTK_TREE_VIEW(treeview), column);

        renderer = gtk_cell_renderer_text_new();
        column = gtk_tree_view_column_new_with_attributes(
            "Nombre", renderer, "text", 1, NULL);
        gtk_tree_view_append_column(GTK_TREE_VIEW(treeview), column);
    }

    /* Afficher les données */
    gtk_tree_view_set_model(GTK_TREE_VIEW(treeview),
                            GTK_TREE_MODEL(store));

        g_object_unref(store);

    /* Créer le modèle du tableau des bases */
    storeBase = gtk_list_store_new(2, G_TYPE_STRING, G_TYPE_STRING);

    /* Ajouter les statistiques par base */
    sprintf(nombre, "%d", nbTunis);
    gtk_list_store_append(storeBase, &iterBase);
    gtk_list_store_set(storeBase, &iterBase,
                       0, "Tunis", 1, nombre, -1);

    sprintf(nombre, "%d", nbSfax);
    gtk_list_store_append(storeBase, &iterBase);
    gtk_list_store_set(storeBase, &iterBase,
                       0, "Sfax", 1, nombre, -1);

    sprintf(nombre, "%d", nbDjerba);
    gtk_list_store_append(storeBase, &iterBase);
    gtk_list_store_set(storeBase, &iterBase,
                       0, "Djerba", 1, nombre, -1);

    sprintf(nombre, "%d", nbMonastir);
    gtk_list_store_append(storeBase, &iterBase);
    gtk_list_store_set(storeBase, &iterBase,
                       0, "Monastir", 1, nombre, -1);

    sprintf(nombre, "%d", nbTozeur);
    gtk_list_store_append(storeBase, &iterBase);
    gtk_list_store_set(storeBase, &iterBase,
                       0, "Tozeur", 1, nombre, -1);

    /* Récupérer le tableau des bases */
    treeviewBase = lookup_widget(GTK_WIDGET(button),
                                 "BItreeviewStatBase");

    /* Créer les colonnes si elles n'existent pas */
    if (gtk_tree_view_get_column(GTK_TREE_VIEW(treeviewBase), 0) == NULL)
    {
        GtkCellRenderer *renderer;
        GtkTreeViewColumn *column;

        renderer = gtk_cell_renderer_text_new();
        column = gtk_tree_view_column_new_with_attributes(
            "Base", renderer, "text", 0, NULL);
        gtk_tree_view_append_column(GTK_TREE_VIEW(treeviewBase), column);

        renderer = gtk_cell_renderer_text_new();
        column = gtk_tree_view_column_new_with_attributes(
            "Nombre", renderer, "text", 1, NULL);
        gtk_tree_view_append_column(GTK_TREE_VIEW(treeviewBase), column);
    }

    /* Afficher les données */
    gtk_tree_view_set_model(GTK_TREE_VIEW(treeviewBase),
                            GTK_TREE_MODEL(storeBase));

       g_object_unref(storeBase);

    /* Créer le modèle du tableau des expériences */
    storeHeures = gtk_list_store_new(2, G_TYPE_STRING, G_TYPE_STRING);

    /* Ajouter les statistiques par expérience */
    sprintf(nombre, "%d", exp0a5);
    gtk_list_store_append(storeHeures, &iterHeures);
    gtk_list_store_set(storeHeures, &iterHeures,
                       0, "0 à 5 ans", 1, nombre, -1);

    sprintf(nombre, "%d", exp6a10);
    gtk_list_store_append(storeHeures, &iterHeures);
    gtk_list_store_set(storeHeures, &iterHeures,
                       0, "6 à 10 ans", 1, nombre, -1);

    sprintf(nombre, "%d", exp11a15);
    gtk_list_store_append(storeHeures, &iterHeures);
    gtk_list_store_set(storeHeures, &iterHeures,
                       0, "11 à 15 ans", 1, nombre, -1);

    sprintf(nombre, "%d", expPlus15);
    gtk_list_store_append(storeHeures, &iterHeures);
    gtk_list_store_set(storeHeures, &iterHeures,
                       0, "Plus de 15 ans", 1, nombre, -1);

    /* Récupérer le tableau des expériences */
    treeviewHeures = lookup_widget(GTK_WIDGET(button),
                                   "BItreeviewStatHeures");

    /* Créer les colonnes si elles n'existent pas */
    if (gtk_tree_view_get_column(GTK_TREE_VIEW(treeviewHeures), 0) == NULL)
    {
        GtkCellRenderer *renderer;
        GtkTreeViewColumn *column;

        renderer = gtk_cell_renderer_text_new();
        column = gtk_tree_view_column_new_with_attributes(
            "Expérience", renderer, "text", 0, NULL);
        gtk_tree_view_append_column(GTK_TREE_VIEW(treeviewHeures), column);

        renderer = gtk_cell_renderer_text_new();
        column = gtk_tree_view_column_new_with_attributes(
            "Nombre", renderer, "text", 1, NULL);
        gtk_tree_view_append_column(GTK_TREE_VIEW(treeviewHeures), column);
    }

    /* Afficher les données */
    gtk_tree_view_set_model(GTK_TREE_VIEW(treeviewHeures),
                            GTK_TREE_MODEL(storeHeures));

    g_object_unref(storeHeures);
}
