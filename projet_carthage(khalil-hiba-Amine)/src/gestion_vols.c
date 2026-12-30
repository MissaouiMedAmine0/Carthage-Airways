#ifdef HAVE_CONFIG_H
#  include <config.h>
#endif

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <gtk/gtk.h>
#include <glib/gstdio.h>

#include "gestion_vols.h"
#include "interface.h"
#include "support.h"
#include "fond.h"

/* ===================== Données (fichiers texte) ===================== */

typedef struct
{
  char id[20], depart[50], destination[50], date[11];
  char hdep[6], harr[6], avion[30];
  int capacite, passagers;
} Vol;

enum { C_ID, C_DEP, C_DEST, C_DATE, C_HD, C_HA, C_AVION, C_CAP, C_PASS, C_STATUT, NB_COL };

static GtkWidget *win_accueil, *win_admin, *win_passager;
static gboolean retour_menu_vols (GtkWidget *w, GdkEvent *e, gpointer data);
static char *dossier;              /* dossier des fichiers texte        */
static char id_selection[20];      /* vol sélectionné côté admin        */
static GString *lignes_invalides;  /* lignes illisibles, à conserver    */

static char *
chemin (const char *nom)
{
  return g_build_filename (dossier, nom, NULL);
}

/* Retourne les lignes d'un fichier (tableau vide s'il n'existe pas). */
static char **
lire_lignes (const char *nom)
{
  char *p = chemin (nom), *contenu = NULL;
  char **lignes;

  g_file_get_contents (p, &contenu, NULL, NULL);
  lignes = g_strsplit (contenu ? contenu : "", "\n", -1);
  g_free (contenu);
  g_free (p);
  return lignes;
}

static void
message (GtkWidget *parent, GtkMessageType type, const char *texte)
{
  GtkWidget *d = gtk_message_dialog_new (GTK_WINDOW (parent), GTK_DIALOG_MODAL,
                                         type, GTK_BUTTONS_OK, "%s", texte);
  gtk_dialog_run (GTK_DIALOG (d));
  gtk_widget_destroy (d);
}

static gboolean
confirmer (GtkWidget *parent, const char *texte)
{
  GtkWidget *d = gtk_message_dialog_new (GTK_WINDOW (parent), GTK_DIALOG_MODAL,
                                         GTK_MESSAGE_QUESTION, GTK_BUTTONS_YES_NO,
                                         "%s", texte);
  int r = gtk_dialog_run (GTK_DIALOG (d));
  gtk_widget_destroy (d);
  return r == GTK_RESPONSE_YES;
}

static gboolean
ecrire (const char *nom, const char *contenu)
{
  char *p = chemin (nom);
  gboolean ok = g_file_set_contents (p, contenu, -1, NULL);

  g_free (p);
  if (!ok)
    message (NULL, GTK_MESSAGE_ERROR, "Impossible d'écrire le fichier de données.");
  return ok;
}

static GArray *
charger_vols (void)
{
  GArray *t = g_array_new (FALSE, TRUE, sizeof (Vol));
  char **lignes = lire_lignes ("vols.txt");
  int i;

  g_string_truncate (lignes_invalides, 0);
  for (i = 0; lignes[i]; i++)
    {
      char **c;
      g_strchomp (lignes[i]);
      if (!*lignes[i])
        continue;
      c = g_strsplit (lignes[i], ";", -1);
      if (g_strv_length (c) == 10)
        {
          Vol v;
          memset (&v, 0, sizeof v);
          g_strlcpy (v.id, c[0], sizeof v.id);
          g_strlcpy (v.depart, c[1], sizeof v.depart);
          g_strlcpy (v.destination, c[2], sizeof v.destination);
          g_strlcpy (v.date, c[3], sizeof v.date);
          g_strlcpy (v.hdep, c[4], sizeof v.hdep);
          g_strlcpy (v.harr, c[5], sizeof v.harr);
          g_strlcpy (v.avion, c[6], sizeof v.avion);
          v.capacite = atoi (c[7]);
          v.passagers = atoi (c[8]);
          g_array_append_val (t, v);
        }
      else
        g_string_append_printf (lignes_invalides, "%s\n", lignes[i]);
      g_strfreev (c);
    }
  g_strfreev (lignes);
  return t;
}

static int
calculer_duree (const char *d, const char *a)
{
  int h1, m1, h2, m2, n1 = 0, n2 = 0, duree;

  if (sscanf (d, "%d:%d%n", &h1, &m1, &n1) != 2 || d[n1]
      || sscanf (a, "%d:%d%n", &h2, &m2, &n2) != 2 || a[n2])
    return -1;
  if (h1 < 0 || h1 > 23 || h2 < 0 || h2 > 23 || m1 < 0 || m1 > 59 || m2 < 0 || m2 > 59)
    return -1;
  duree = (h2 * 60 + m2) - (h1 * 60 + m1);
  return duree > 0 ? duree : -1;
}

/* La durée est le 10e champ du fichier : elle est recalculée à l'écriture. */
static gboolean
sauver_vols (GArray *t)
{
  GString *s = g_string_new (NULL);
  gboolean ok;
  guint i;

  for (i = 0; i < t->len; i++)
    {
      Vol *v = &g_array_index (t, Vol, i);
      int d = calculer_duree (v->hdep, v->harr);
      g_string_append_printf (s, "%s;%s;%s;%s;%s;%s;%s;%d;%d;%d\n",
                              v->id, v->depart, v->destination, v->date,
                              v->hdep, v->harr, v->avion, v->capacite,
                              v->passagers, d > 0 ? d : 0);
    }
  g_string_append (s, lignes_invalides->str);
  ok = ecrire ("vols.txt", s->str);
  g_string_free (s, TRUE);
  return ok;
}

static int
trouver_vol (GArray *t, const char *id)
{
  guint i;
  for (i = 0; i < t->len; i++)
    if (g_ascii_strcasecmp (g_array_index (t, Vol, i).id, id) == 0)
      return i;
  return -1;
}

/* Fichiers annexes au format "idvol;valeur" (équipages, annulations). */
static char *
lire_valeur (const char *fichier, const char *id)
{
  char **l = lire_lignes (fichier);
  char *res = NULL;
  int i;

  for (i = 0; l[i] && !res; i++)
    {
      char *sep = strchr (l[i], ';');
      if (sep && (gsize) (sep - l[i]) == strlen (id)
          && g_ascii_strncasecmp (l[i], id, strlen (id)) == 0)
        res = g_strdup (sep + 1);
    }
  g_strfreev (l);
  return res;
}

/* valeur == NULL : supprime l'entrée du vol. */
static void
ecrire_valeur (const char *fichier, const char *id, const char *valeur)
{
  char **l = lire_lignes (fichier);
  char *prefixe = g_strdup_printf ("%s;", id);
  GString *s = g_string_new (NULL);
  int i;

  for (i = 0; l[i]; i++)
    if (*l[i] && g_ascii_strncasecmp (l[i], prefixe, strlen (prefixe)) != 0)
      g_string_append_printf (s, "%s\n", l[i]);
  if (valeur)
    g_string_append_printf (s, "%s%s\n", prefixe, valeur);
  ecrire (fichier, s->str);
  g_string_free (s, TRUE);
  g_free (prefixe);
  g_strfreev (l);
}

static gboolean
est_annule (const char *id)
{
  char *v = lire_valeur ("annules.txt", id);
  gboolean r = v != NULL;
  g_free (v);
  return r;
}

/* Même avion, même date, horaires qui se chevauchent. */
static const char *
conflit_avion (GArray *t, const Vol *v)
{
  guint i;
  if (strcmp (v->avion, "-") == 0)
    return NULL;
  for (i = 0; i < t->len; i++)
    {
      Vol *o = &g_array_index (t, Vol, i);
      if (g_ascii_strcasecmp (o->id, v->id) != 0
          && g_ascii_strcasecmp (o->avion, v->avion) == 0
          && strcmp (o->date, v->date) == 0
          && strcmp (v->hdep, o->harr) < 0 && strcmp (o->hdep, v->harr) < 0
          && !est_annule (o->id))
        return o->id;
    }
  return NULL;
}

/* Retourne NULL si le vol est valide, sinon le message d'erreur. */
static const char *
erreur_vol (const Vol *v)
{
  const char *champs[] = { v->id, v->depart, v->destination, v->date,
                           v->hdep, v->harr, v->avion };
  int j, m, a, n = 0;

  for (j = 0; j < 7; j++)
    {
      if (!*champs[j])
        return "Tous les champs du vol sont obligatoires.";
      if (strpbrk (champs[j], ";\n"))
        return "Le caractère ';' est interdit.";
    }
  if (g_utf8_collate (v->depart, v->destination) == 0
      || g_ascii_strcasecmp (v->depart, v->destination) == 0)
    return "Le départ et la destination doivent être différents.";
  if (strlen (v->date) != 10
      || sscanf (v->date, "%2d/%2d/%4d%n", &j, &m, &a, &n) != 3 || n != 10
      || !g_date_valid_dmy (j, m, a))
    return "Date invalide (format JJ/MM/AAAA).";
  if (strlen (v->hdep) != 5 || strlen (v->harr) != 5
      || calculer_duree (v->hdep, v->harr) < 0)
    return "Horaires invalides (HH:MM, arrivée après le départ).";
  if (v->passagers < 0 || v->capacite < 0)
    return "Capacité et passagers doivent être positifs.";
  if (strcmp (v->avion, "-") != 0)
    {
      if (v->capacite == 0)
        return "La capacité de l'avion doit être supérieure à 0.";
      if (v->passagers > v->capacite)
        return "Le nombre de passagers dépasse la capacité.";
    }
  return NULL;
}

/* ===================== Outils d'interface ===================== */

static const char *
texte (GtkWidget *w, const char *nom)
{
  return gtk_entry_get_text (GTK_ENTRY (lookup_widget (w, nom)));
}

static void
mettre (GtkWidget *w, const char *nom, const char *val)
{
  gtk_entry_set_text (GTK_ENTRY (lookup_widget (w, nom)), val);
}

static void
statut (const char *s)
{
  gtk_label_set_text (GTK_LABEL (lookup_widget (win_admin, "status_admin")), s);
}

/* Recherche partielle sans tenir compte de la casse. */
static gboolean
contient (const char *valeur, const char *motif)
{
  char *a = g_utf8_casefold (valeur, -1), *b = g_utf8_casefold (motif, -1);
  gboolean r = strstr (a, b) != NULL;
  g_free (a);
  g_free (b);
  return r;
}

static void
creer_colonnes (GtkWidget *tree)
{
  static const char *titres[] = { "Vol", "Départ", "Destination", "Date", "H. départ",
                                  "H. arrivée", "Avion", "Capacité", "Passagers", "Statut" };
  int i;
  for (i = 0; i < NB_COL; i++)
    {
      GtkTreeViewColumn *c = gtk_tree_view_column_new_with_attributes
        (titres[i], gtk_cell_renderer_text_new (), "text", i, NULL);
      gtk_tree_view_column_set_resizable (c, TRUE);
      gtk_tree_view_column_set_sort_column_id (c, i);
      gtk_tree_view_append_column (GTK_TREE_VIEW (tree), c);
    }
}

static GtkListStore *
nouveau_modele (void)
{
  return gtk_list_store_new (NB_COL, G_TYPE_STRING, G_TYPE_STRING, G_TYPE_STRING,
                             G_TYPE_STRING, G_TYPE_STRING, G_TYPE_STRING,
                             G_TYPE_STRING, G_TYPE_INT, G_TYPE_INT, G_TYPE_STRING);
}

static void
ajouter_ligne (GtkListStore *m, const Vol *v)
{
  GtkTreeIter it;
  gtk_list_store_append (m, &it);
  gtk_list_store_set (m, &it, C_ID, v->id, C_DEP, v->depart, C_DEST, v->destination,
                      C_DATE, v->date, C_HD, v->hdep, C_HA, v->harr,
                      C_AVION, v->avion, C_CAP, v->capacite, C_PASS, v->passagers,
                      C_STATUT, est_annule (v->id) ? "Annulé" : "Programmé", -1);
}

static void
afficher_modele (GtkWidget *fenetre, const char *tree, GtkListStore *m)
{
  gtk_tree_view_set_model (GTK_TREE_VIEW (lookup_widget (fenetre, tree)),
                           GTK_TREE_MODEL (m));
  g_object_unref (m);
}

/* recherche : texte libre ; dep/dest/date : critères. NULL ou "" = tous. */
static int
remplir (GtkWidget *fenetre, const char *tree, const char *recherche,
         const char *dep, const char *dest, const char *date)
{
  GArray *t = charger_vols ();
  GtkListStore *m = nouveau_modele ();
  int n = 0;
  guint i;

  for (i = 0; i < t->len; i++)
    {
      Vol *v = &g_array_index (t, Vol, i);
      if (recherche && *recherche
          && !(contient (v->id, recherche) || contient (v->depart, recherche)
               || contient (v->destination, recherche) || contient (v->date, recherche)
               || contient (v->avion, recherche)))
        continue;
      if ((dep && *dep && !contient (v->depart, dep))
          || (dest && *dest && !contient (v->destination, dest))
          || (date && *date && strcmp (v->date, date) != 0))
        continue;
      ajouter_ligne (m, v);
      n++;
    }
  g_array_free (t, TRUE);
  afficher_modele (fenetre, tree, m);
  return n;
}

static void
actualiser_admin (void)
{
  remplir (win_admin, "tree_admin", NULL, NULL, NULL, NULL);
}

/* Identifiant de la ligne sélectionnée dans un tableau. */
static gboolean
id_tableau (GtkTreeView *tree, char *id, gsize taille)
{
  GtkTreeModel *m;
  GtkTreeIter it;
  char *v;

  if (!gtk_tree_selection_get_selected (gtk_tree_view_get_selection (tree), &m, &it))
    return FALSE;
  gtk_tree_model_get (m, &it, C_ID, &v, -1);
  g_strlcpy (id, v, taille);
  g_free (v);
  return TRUE;
}

static void
vider_formulaire (void)
{
  static const char *noms[] = { "entry_id", "entry_depart", "entry_destination",
    "entry_date", "entry_hdepart", "entry_harrivee", "entry_avion",
    "entry_capacite", "entry_passagers", "entry_recherche_admin" };
  guint i;
  for (i = 0; i < G_N_ELEMENTS (noms); i++)
    mettre (win_admin, noms[i], "");
  id_selection[0] = '\0';
  gtk_tree_selection_unselect_all (gtk_tree_view_get_selection
    (GTK_TREE_VIEW (lookup_widget (win_admin, "tree_admin"))));
  statut ("Sélectionnez un vol pour afficher ou modifier ses informations.");
}

static void
remplir_formulaire (const Vol *v)
{
  char n[16];
  mettre (win_admin, "entry_id", v->id);
  mettre (win_admin, "entry_depart", v->depart);
  mettre (win_admin, "entry_destination", v->destination);
  mettre (win_admin, "entry_date", v->date);
  mettre (win_admin, "entry_hdepart", v->hdep);
  mettre (win_admin, "entry_harrivee", v->harr);
  mettre (win_admin, "entry_avion", strcmp (v->avion, "-") ? v->avion : "");
  g_snprintf (n, sizeof n, "%d", v->capacite);
  mettre (win_admin, "entry_capacite", n);
  g_snprintf (n, sizeof n, "%d", v->passagers);
  mettre (win_admin, "entry_passagers", n);
}

static gboolean
lire_entier (const char *s, int *val)
{
  char *fin;
  long n = strtol (s, &fin, 10);
  if (fin == s || *fin || n < 0 || n > 100000)
    return FALSE;
  *val = n;
  return TRUE;
}

static void
copier_champ (char *dest, gsize taille, const char *nom)
{
  char *s = g_strstrip (g_strdup (texte (win_admin, nom)));
  g_strlcpy (dest, s, taille);
  g_free (s);
}

static const char *
lire_formulaire (Vol *v)
{
  memset (v, 0, sizeof *v);
  copier_champ (v->id, sizeof v->id, "entry_id");
  copier_champ (v->depart, sizeof v->depart, "entry_depart");
  copier_champ (v->destination, sizeof v->destination, "entry_destination");
  copier_champ (v->date, sizeof v->date, "entry_date");
  copier_champ (v->hdep, sizeof v->hdep, "entry_hdepart");
  copier_champ (v->harr, sizeof v->harr, "entry_harrivee");
  copier_champ (v->avion, sizeof v->avion, "entry_avion");
  if (!*v->avion)
    strcpy (v->avion, "-");
  if (strcmp (v->avion, "-") != 0
      && !lire_entier (texte (win_admin, "entry_capacite"), &v->capacite))
    return "La capacité doit être un nombre entier.";
  if (!lire_entier (texte (win_admin, "entry_passagers"), &v->passagers))
    return "Le nombre de passagers doit être un nombre entier.";
  return erreur_vol (v);
}

/* Charge le vol sélectionné ; affiche un message s'il n'y en a pas. */
static int
vol_selectionne (GArray *t)
{
  int i = *id_selection ? trouver_vol (t, id_selection) : -1;
  if (i < 0)
    message (win_admin, GTK_MESSAGE_WARNING,
             "Sélectionnez d'abord un vol dans l'onglet « Gestion des vols ».");
  return i;
}

static void
afficher_details (GtkWidget *parent, const Vol *v, gboolean admin)
{
  int d = calculer_duree (v->hdep, v->harr);
  char *equipage = lire_valeur ("equipages.txt", v->id);
  int places = v->capacite - v->passagers;
  GString *s = g_string_new (NULL);

  g_string_printf (s, "Vol %s (%s)\n\n%s → %s\nDate : %s\nHoraires : %s - %s\n",
                   v->id, est_annule (v->id) ? "Annulé" : "Programmé",
                   v->depart, v->destination, v->date, v->hdep, v->harr);
  if (d > 0)
    g_string_append_printf (s, "Durée : %d h %02d min\n", d / 60, d % 60);
  g_string_append_printf (s, "Avion : %s\nPlaces disponibles : %d\n",
                          strcmp (v->avion, "-") ? v->avion : "non affecté",
                          est_annule (v->id) || places < 0 ? 0 : places);
  if (admin)
    g_string_append_printf (s, "Capacité : %d\nPassagers : %d\nÉquipage : %s\n",
                            v->capacite, v->passagers,
                            equipage ? equipage : "non affecté");
  message (parent, GTK_MESSAGE_INFO, s->str);
  g_string_free (s, TRUE);
  g_free (equipage);
}

/* Boîte de saisie : n champs (val = valeurs initiales puis résultats). */
static gboolean
saisir (GtkWidget *parent, const char *titre, int n, const char **libelles, char **val)
{
  GtkWidget *d, *table, *champ[4];
  gboolean ok;
  int i;

  d = gtk_dialog_new_with_buttons (titre, GTK_WINDOW (parent), GTK_DIALOG_MODAL,
                                   GTK_STOCK_CANCEL, GTK_RESPONSE_CANCEL,
                                   GTK_STOCK_OK, GTK_RESPONSE_OK, NULL);
  gtk_dialog_set_default_response (GTK_DIALOG (d), GTK_RESPONSE_OK);
  table = gtk_table_new (n, 2, FALSE);
  gtk_container_set_border_width (GTK_CONTAINER (table), 12);
  gtk_table_set_row_spacings (GTK_TABLE (table), 8);
  gtk_table_set_col_spacings (GTK_TABLE (table), 10);
  for (i = 0; i < n; i++)
    {
      champ[i] = gtk_entry_new ();
      gtk_entry_set_text (GTK_ENTRY (champ[i]), val[i] ? val[i] : "");
      gtk_entry_set_activates_default (GTK_ENTRY (champ[i]), TRUE);
      gtk_table_attach_defaults (GTK_TABLE (table), gtk_label_new (libelles[i]), 0, 1, i, i + 1);
      gtk_table_attach_defaults (GTK_TABLE (table), champ[i], 1, 2, i, i + 1);
    }
  gtk_box_pack_start (GTK_BOX (GTK_DIALOG (d)->vbox), table, TRUE, TRUE, 0);
  gtk_widget_show_all (table);
  ok = gtk_dialog_run (GTK_DIALOG (d)) == GTK_RESPONSE_OK;
  for (i = 0; i < n; i++)
    {
      g_free (val[i]);
      val[i] = ok ? g_strstrip (g_strdup (gtk_entry_get_text (GTK_ENTRY (champ[i])))) : NULL;
    }
  gtk_widget_destroy (d);
  return ok;
}

/* ===================== Connexion ===================== */

static char *
hacher (const char *mdp)
{
  return g_compute_checksum_for_string (G_CHECKSUM_SHA256, mdp, -1);
}

/* mdp_hache == NULL : vérifie seulement que le nom existe. */
static gboolean
compte_existe (const char *role, const char *nom, const char *mdp_hache)
{
  char **l = lire_lignes ("comptes.txt");
  gboolean trouve = FALSE;
  int i;

  for (i = 0; l[i] && !trouve; i++)
    {
      char **c = g_strsplit (g_strchomp (l[i]), ";", 3);
      trouve = g_strv_length (c) == 3 && strcmp (c[0], role) == 0
               && strcmp (c[1], nom) == 0
               && (!mdp_hache || strcmp (c[2], mdp_hache) == 0);
      g_strfreev (c);
    }
  g_strfreev (l);
  return trouve;
}

static void
ajouter_compte (const char *role, const char *nom, const char *mdp)
{
  char **l = lire_lignes ("comptes.txt");
  GString *s = g_string_new (NULL);
  char *h = hacher (mdp);
  int i;

  for (i = 0; l[i]; i++)
    if (*l[i])
      g_string_append_printf (s, "%s\n", l[i]);
  g_string_append_printf (s, "%s;%s;%s\n", role, nom, h);
  ecrire ("comptes.txt", s->str);
  g_string_free (s, TRUE);
  g_free (h);
  g_strfreev (l);
}

static gboolean
connexion (const char *role)
{
  const char *lib[] = { "Nom d'utilisateur", "Mot de passe" };
  gboolean passager = strcmp (role, "passager") == 0;
  GtkWidget *d, *table, *nom, *mdp;
  gboolean ok = FALSE;
  int i, r;

  d = gtk_dialog_new_with_buttons (passager ? "Connexion passager" : "Connexion administrateur",
                                   GTK_WINDOW (win_accueil), GTK_DIALOG_MODAL, NULL);
  if (passager)
    gtk_dialog_add_button (GTK_DIALOG (d), "Créer un compte", GTK_RESPONSE_APPLY);
  gtk_dialog_add_button (GTK_DIALOG (d), GTK_STOCK_CANCEL, GTK_RESPONSE_CANCEL);
  gtk_dialog_add_button (GTK_DIALOG (d), "Se connecter", GTK_RESPONSE_OK);
  gtk_dialog_set_default_response (GTK_DIALOG (d), GTK_RESPONSE_OK);

  table = gtk_table_new (2, 2, FALSE);
  gtk_container_set_border_width (GTK_CONTAINER (table), 16);
  gtk_table_set_row_spacings (GTK_TABLE (table), 8);
  gtk_table_set_col_spacings (GTK_TABLE (table), 10);
  nom = gtk_entry_new ();
  mdp = gtk_entry_new ();
  gtk_entry_set_visibility (GTK_ENTRY (mdp), FALSE);
  gtk_entry_set_activates_default (GTK_ENTRY (nom), TRUE);
  gtk_entry_set_activates_default (GTK_ENTRY (mdp), TRUE);
  for (i = 0; i < 2; i++)
    gtk_table_attach_defaults (GTK_TABLE (table), gtk_label_new (lib[i]), 0, 1, i, i + 1);
  gtk_table_attach_defaults (GTK_TABLE (table), nom, 1, 2, 0, 1);
  gtk_table_attach_defaults (GTK_TABLE (table), mdp, 1, 2, 1, 2);
  gtk_box_pack_start (GTK_BOX (GTK_DIALOG (d)->vbox), table, TRUE, TRUE, 0);
  gtk_widget_show_all (table);

  while (!ok)
    {
      const char *n, *p;
      r = gtk_dialog_run (GTK_DIALOG (d));
      if (r != GTK_RESPONSE_OK && r != GTK_RESPONSE_APPLY)
        break;
      n = gtk_entry_get_text (GTK_ENTRY (nom));
      p = gtk_entry_get_text (GTK_ENTRY (mdp));
      if (r == GTK_RESPONSE_OK)
        {
          char *h = hacher (p);
          ok = compte_existe (role, n, h);
          g_free (h);
          if (!ok)
            message (d, GTK_MESSAGE_ERROR, "Nom d'utilisateur ou mot de passe incorrect.");
        }
      else if (!*n || strchr (n, ';') || strlen (p) < 6)
        message (d, GTK_MESSAGE_WARNING,
                 "Saisissez un nom (sans ';') et un mot de passe d'au moins 6 caractères.");
      else if (compte_existe (role, n, NULL))
        message (d, GTK_MESSAGE_WARNING, "Ce nom d'utilisateur existe déjà.");
      else
        {
          ajouter_compte (role, n, p);
          message (d, GTK_MESSAGE_INFO, "Compte créé. Cliquez sur « Se connecter ».");
        }
    }
  gtk_widget_destroy (d);
  return ok;
}

/* ===================== Initialisation ===================== */

static gboolean
dessiner_bandeau (GtkWidget *w, GdkEventExpose *e, gpointer data)
{
  cairo_t *cr = gdk_cairo_create (w->window);
  cairo_set_source_rgb (cr, 0.07, 0.20, 0.36);
  cairo_rectangle (cr, w->allocation.x, w->allocation.y,
                   w->allocation.width, w->allocation.height);
  cairo_fill (cr);
  cairo_destroy (cr);
  return FALSE;
}

static void
libelle (GtkWidget *fenetre, const char *nom, const char *lib)
{
  GtkButton *b = GTK_BUTTON (lookup_widget (fenetre, nom));
  gtk_button_set_use_stock (b, FALSE);
  gtk_button_set_label (b, lib);
}

/* La croix d'un espace revient à l'accueil au lieu de détruire la fenêtre. */
static gboolean
fermer_espace (GtkWidget *w, GdkEvent *e, gpointer data)
{
  gtk_widget_hide (w);
  gtk_widget_show (win_accueil);
  return TRUE;
}

/* Cherche vols.txt près de l'exécutable, puis dans le dossier courant. */
static char *
trouver_dossier (void)
{
  char *exe = g_file_read_link ("/proc/self/exe", NULL);
  char *rep = exe ? g_path_get_dirname (exe) : g_strdup (".");
  const char *essais[] = { "..", "." };
  char *res = NULL;
  int i;

  for (i = 0; i < 2 && !res; i++)
    {
      char *f = g_build_filename (rep, essais[i], "vols.txt", NULL);
      if (g_file_test (f, G_FILE_TEST_EXISTS))
        res = g_path_get_dirname (f);
      g_free (f);
    }
  g_free (exe);
  g_free (rep);
  return res ? res : g_get_current_dir ();
}

void
init_application (GtkWidget *accueil, GtkWidget *admin, GtkWidget *passager)
{
  static const char *admin_b[][2] = {
    { "btn_deconnexion_admin", "Retour" }, { "btn_rechercher_admin", "Rechercher" },
    { "btn_filtrer", "Filtrer" }, { "btn_actualiser", "Actualiser" },
    { "btn_ajouter", "Ajouter" }, { "btn_modifier", "Modifier" },
    { "btn_supprimer", "Supprimer" }, { "btn_reinitialiser", "Réinitialiser" },
    { "btn_calculer_duree", "Calculer durée" }, { "btn_details_admin", "Détails" },
    { "btn_affecter_avion", "Affecter l'avion" }, { "btn_verifier_coherence", "Vérifier" },
    { "btn_annuler_cascade", "Annuler le vol" }, { "btn_liberer_avion", "Libérer l'avion" },
    { "btn_liberer_equipage", "Libérer l'équipage" }, { "btn_exporter", "Exporter" } };
  guint i;
  char *p;

  win_accueil = accueil;
  win_admin = admin;
  win_passager = passager;
  dossier = trouver_dossier ();
  lignes_invalides = g_string_new (NULL);

  p = chemin ("comptes.txt");
  if (!g_file_test (p, G_FILE_TEST_EXISTS))
    {
      ajouter_compte ("admin", "admin", "admin123");
      ajouter_compte ("passager", "passager", "passager123");
    }
  g_free (p);

  for (i = 0; i < G_N_ELEMENTS (admin_b); i++)
    libelle (admin, admin_b[i][0], admin_b[i][1]);
  libelle (passager, "btn_retour_passager", "Retour");
  libelle (passager, "btn_rechercher_passager", "Rechercher");
  libelle (passager, "btn_effacer_recherche", "Effacer");
  libelle (passager, "btn_details_passager", "Afficher détails");
  libelle (passager, "btn_actualiser_passager", "Actualiser");

  g_signal_connect (lookup_widget (accueil, "header_accueil"), "expose-event",
                    G_CALLBACK (dessiner_bandeau), NULL);
  g_signal_connect (lookup_widget (admin, "admin_header"), "expose-event",
                    G_CALLBACK (dessiner_bandeau), NULL);
  g_signal_connect (lookup_widget (passager, "pass_header"), "expose-event",
                    G_CALLBACK (dessiner_bandeau), NULL);

  creer_colonnes (lookup_widget (admin, "tree_admin"));
  creer_colonnes (lookup_widget (passager, "tree_passager"));

  g_signal_connect (accueil, "destroy", G_CALLBACK (gtk_main_quit), NULL);
  g_signal_connect (admin, "delete-event", G_CALLBACK (fermer_espace), NULL);
  g_signal_connect (passager, "delete-event", G_CALLBACK (fermer_espace), NULL);
}

/* ===================== Accueil ===================== */

void
vols_on_btn_admin_clicked                   (GtkButton       *button,
                                        gpointer         user_data)
{
  if (!connexion ("admin"))
    return;
  actualiser_admin ();
  vider_formulaire ();
  gtk_widget_hide (win_accueil);
  gtk_widget_show (win_admin);
}


void
vols_on_btn_passager_clicked                (GtkButton       *button,
                                        gpointer         user_data)
{
  if (!connexion ("passager"))
    return;
  vols_on_btn_effacer_recherche_clicked (GTK_BUTTON (lookup_widget (win_passager,
                                    "btn_effacer_recherche")), NULL);
  gtk_widget_hide (win_accueil);
  gtk_widget_show (win_passager);
}


/* ===================== Administrateur ===================== */

void
vols_on_btn_retour_admin_clicked            (GtkButton       *button,
                                        gpointer         user_data)
{
  vider_formulaire ();
  retour_menu_vols (win_admin, NULL, NULL);
}


void
vols_on_btn_rechercher_admin_clicked        (GtkButton       *button,
                                        gpointer         user_data)
{
  char s[64];
  int n = remplir (win_admin, "tree_admin",
                   texte (win_admin, "entry_recherche_admin"), NULL, NULL, NULL);
  id_selection[0] = '\0';
  g_snprintf (s, sizeof s, "%d vol(s) trouvé(s).", n);
  statut (s);
}


void
vols_on_btn_filtrer_clicked                 (GtkButton       *button,
                                        gpointer         user_data)
{
  const char *lib[] = { "Ville de départ", "Destination", "Date JJ/MM/AAAA" };
  char *val[3] = { NULL, NULL, NULL };
  char s[64];
  int i, n;

  if (!saisir (win_admin, "Filtrer les vols (champ vide = tous)", 3, lib, val))
    return;
  n = remplir (win_admin, "tree_admin", NULL, val[0], val[1], val[2]);
  id_selection[0] = '\0';
  g_snprintf (s, sizeof s, "Filtre appliqué : %d vol(s).", n);
  statut (s);
  for (i = 0; i < 3; i++)
    g_free (val[i]);
}


void
vols_on_btn_actualiser_clicked              (GtkButton       *button,
                                        gpointer         user_data)
{
  actualiser_admin ();
  vider_formulaire ();
  statut ("Liste actualisée.");
}


void
vols_on_btn_ajouter_clicked                 (GtkButton       *button,
                                        gpointer         user_data)
{
  Vol v;
  const char *err = lire_formulaire (&v), *autre;
  GArray *t;

  if (err)
    {
      message (win_admin, GTK_MESSAGE_ERROR, err);
      return;
    }
  t = charger_vols ();
  if (trouver_vol (t, v.id) >= 0)
    message (win_admin, GTK_MESSAGE_ERROR, "Cet identifiant existe déjà.");
  else if ((autre = conflit_avion (t, &v)))
    message (win_admin, GTK_MESSAGE_ERROR, "Cet avion est déjà occupé sur ce créneau.");
  else
    {
      g_array_append_val (t, v);
      if (sauver_vols (t))
        {
          ecrire_valeur ("annules.txt", v.id, NULL);
          ecrire_valeur ("equipages.txt", v.id, NULL);
          actualiser_admin ();
          vider_formulaire ();
          statut ("Vol ajouté.");
        }
    }
  g_array_free (t, TRUE);
}


void
vols_on_btn_modifier_clicked                (GtkButton       *button,
                                        gpointer         user_data)
{
  Vol v;
  const char *err = lire_formulaire (&v);
  GArray *t;
  int i;

  if (err)
    {
      message (win_admin, GTK_MESSAGE_ERROR, err);
      return;
    }
  t = charger_vols ();
  i = trouver_vol (t, v.id);
  if (i < 0)
    message (win_admin, GTK_MESSAGE_ERROR,
             "Aucun vol avec cet identifiant (l'identifiant n'est pas modifiable).");
  else if (est_annule (v.id))
    message (win_admin, GTK_MESSAGE_ERROR, "Un vol annulé ne peut pas être modifié.");
  else if (conflit_avion (t, &v))
    message (win_admin, GTK_MESSAGE_ERROR, "Cet avion est déjà occupé sur ce créneau.");
  else
    {
      g_array_index (t, Vol, i) = v;
      if (sauver_vols (t))
        {
          actualiser_admin ();
          g_strlcpy (id_selection, v.id, sizeof id_selection);
          statut ("Vol modifié.");
        }
    }
  g_array_free (t, TRUE);
}


void
vols_on_btn_supprimer_clicked               (GtkButton       *button,
                                        gpointer         user_data)
{
  GArray *t = charger_vols ();
  int i = vol_selectionne (t);

  if (i >= 0)
    {
      char *q = g_strdup_printf ("Supprimer définitivement le vol %s ?", id_selection);
      if (confirmer (win_admin, q))
        {
          g_array_remove_index (t, i);
          if (sauver_vols (t))
            {
              ecrire_valeur ("annules.txt", id_selection, NULL);
              ecrire_valeur ("equipages.txt", id_selection, NULL);
              actualiser_admin ();
              vider_formulaire ();
              statut ("Vol supprimé.");
            }
        }
      g_free (q);
    }
  g_array_free (t, TRUE);
}


void
vols_on_btn_reinitialiser_clicked           (GtkButton       *button,
                                        gpointer         user_data)
{
  vider_formulaire ();
}


void
vols_on_btn_calculer_duree_clicked          (GtkButton       *button,
                                        gpointer         user_data)
{
  int d = calculer_duree (texte (win_admin, "entry_hdepart"),
                          texte (win_admin, "entry_harrivee"));
  char s[80];

  if (d < 0)
    message (win_admin, GTK_MESSAGE_ERROR,
             "Horaires invalides (HH:MM, arrivée après le départ).");
  else
    {
      g_snprintf (s, sizeof s, "Durée du vol : %d h %02d min", d / 60, d % 60);
      statut (s);
      message (win_admin, GTK_MESSAGE_INFO, s);
    }
}


void
vols_on_btn_details_admin_clicked           (GtkButton       *button,
                                        gpointer         user_data)
{
  GArray *t = charger_vols ();
  int i = vol_selectionne (t);
  if (i >= 0)
    afficher_details (win_admin, &g_array_index (t, Vol, i), TRUE);
  g_array_free (t, TRUE);
}


void
vols_on_tree_admin_cursor_changed           (GtkTreeView     *treeview,
                                        gpointer         user_data)
{
  GArray *t;
  int i;

  if (!id_tableau (treeview, id_selection, sizeof id_selection))
    return;
  t = charger_vols ();
  i = trouver_vol (t, id_selection);
  if (i >= 0)
    {
      char s[64];
      remplir_formulaire (&g_array_index (t, Vol, i));
      g_snprintf (s, sizeof s, "Vol %s sélectionné.", id_selection);
      statut (s);
    }
  g_array_free (t, TRUE);
}


void
vols_on_btn_affecter_avion_clicked          (GtkButton       *button,
                                        gpointer         user_data)
{
  const char *lib[] = { "Avion", "Capacité", "Équipage (noms)" };
  char *val[3];
  GArray *t = charger_vols ();
  int i = vol_selectionne (t), k, cap;
  Vol v;

  if (i < 0)
    goto fin;
  if (est_annule (id_selection))
    {
      message (win_admin, GTK_MESSAGE_ERROR, "Ce vol est annulé.");
      goto fin;
    }
  v = g_array_index (t, Vol, i);
  val[0] = g_strdup (strcmp (v.avion, "-") ? v.avion : "");
  val[1] = v.capacite ? g_strdup_printf ("%d", v.capacite) : g_strdup ("");
  val[2] = lire_valeur ("equipages.txt", v.id);
  if (!saisir (win_admin, "Affecter un avion", 3, lib, val))
    goto fin;

  g_strlcpy (v.avion, val[0], sizeof v.avion);
  if (!*v.avion || !strcmp (v.avion, "-") || strchr (v.avion, ';')
      || !lire_entier (val[1], &cap) || cap == 0)
    message (win_admin, GTK_MESSAGE_ERROR, "Avion ou capacité invalide.");
  else if (cap < v.passagers)
    message (win_admin, GTK_MESSAGE_ERROR,
             "Capacité insuffisante pour les passagers prévus.");
  else if (conflit_avion (t, &v))
    message (win_admin, GTK_MESSAGE_ERROR, "Cet avion est déjà occupé sur ce créneau.");
  else
    {
      v.capacite = cap;
      g_array_index (t, Vol, i) = v;
      if (sauver_vols (t))
        {
          ecrire_valeur ("equipages.txt", v.id, *val[2] ? val[2] : NULL);
          actualiser_admin ();
          remplir_formulaire (&v);
          statut ("Avion affecté.");
        }
    }
  for (k = 0; k < 3; k++)
    g_free (val[k]);
fin:
  g_array_free (t, TRUE);
}


void
vols_on_btn_verifier_coherence_clicked      (GtkButton       *button,
                                        gpointer         user_data)
{
  GArray *t = charger_vols ();
  GString *s = g_string_new (NULL);
  guint i;

  for (i = 0; i < t->len; i++)
    {
      Vol *v = &g_array_index (t, Vol, i);
      const char *err, *autre;
      char *eq;

      if (est_annule (v->id))
        continue;
      if ((err = erreur_vol (v)))
        g_string_append_printf (s, "%s : %s\n", v->id, err);
      if (trouver_vol (t, v->id) != (int) i)
        g_string_append_printf (s, "%s : identifiant en double.\n", v->id);
      if (!strcmp (v->avion, "-"))
        g_string_append_printf (s, "%s : aucun avion affecté.\n", v->id);
      else if ((autre = conflit_avion (t, v)))
        g_string_append_printf (s, "%s : même avion que le vol %s au même moment.\n",
                                v->id, autre);
      if (!(eq = lire_valeur ("equipages.txt", v->id)))
        g_string_append_printf (s, "%s : aucun équipage affecté.\n", v->id);
      g_free (eq);
    }
  if (lignes_invalides->len)
    g_string_append (s, "vols.txt contient des lignes illisibles.\n");
  message (win_admin, s->len ? GTK_MESSAGE_WARNING : GTK_MESSAGE_INFO,
           s->len ? s->str : "Tous les vols sont cohérents.");
  g_string_free (s, TRUE);
  g_array_free (t, TRUE);
}


void
vols_on_btn_annuler_cascade_clicked         (GtkButton       *button,
                                        gpointer         user_data)
{
  GArray *t = charger_vols ();
  int i = vol_selectionne (t);

  if (i >= 0 && est_annule (id_selection))
    message (win_admin, GTK_MESSAGE_INFO, "Ce vol est déjà annulé.");
  else if (i >= 0
           && confirmer (win_admin, "Annuler ce vol, ses réservations, et libérer "
                                    "l'avion et l'équipage ?"))
    {
      Vol *v = &g_array_index (t, Vol, i);
      strcpy (v->avion, "-");
      v->capacite = 0;
      v->passagers = 0;
      if (sauver_vols (t))
        {
          ecrire_valeur ("annules.txt", id_selection, "annule");
          ecrire_valeur ("equipages.txt", id_selection, NULL);
          actualiser_admin ();
          remplir_formulaire (v);
          statut ("Vol annulé.");
        }
    }
  g_array_free (t, TRUE);
}


void
vols_on_btn_liberer_avion_clicked           (GtkButton       *button,
                                        gpointer         user_data)
{
  GArray *t = charger_vols ();
  int i = vol_selectionne (t);

  if (i >= 0 && !strcmp (g_array_index (t, Vol, i).avion, "-"))
    message (win_admin, GTK_MESSAGE_INFO, "Aucun avion n'est affecté à ce vol.");
  else if (i >= 0 && confirmer (win_admin, "Libérer l'avion de ce vol ?"))
    {
      Vol *v = &g_array_index (t, Vol, i);
      strcpy (v->avion, "-");
      v->capacite = 0;
      if (sauver_vols (t))
        {
          actualiser_admin ();
          remplir_formulaire (v);
          statut ("Avion libéré.");
        }
    }
  g_array_free (t, TRUE);
}


void
vols_on_btn_liberer_equipage_clicked        (GtkButton       *button,
                                        gpointer         user_data)
{
  GArray *t = charger_vols ();

  if (vol_selectionne (t) >= 0)
    {
      char *eq = lire_valeur ("equipages.txt", id_selection);
      if (!eq)
        message (win_admin, GTK_MESSAGE_INFO, "Aucun équipage n'est affecté à ce vol.");
      else if (confirmer (win_admin, "Libérer l'équipage de ce vol ?"))
        {
          ecrire_valeur ("equipages.txt", id_selection, NULL);
          statut ("Équipage libéré.");
        }
      g_free (eq);
    }
  g_array_free (t, TRUE);
}


void
vols_on_btn_exporter_clicked                (GtkButton       *button,
                                        gpointer         user_data)
{
  GtkWidget *d = gtk_file_chooser_dialog_new ("Exporter la liste des vols",
    GTK_WINDOW (win_admin), GTK_FILE_CHOOSER_ACTION_SAVE,
    GTK_STOCK_CANCEL, GTK_RESPONSE_CANCEL, GTK_STOCK_SAVE, GTK_RESPONSE_ACCEPT, NULL);

  gtk_file_chooser_set_current_name (GTK_FILE_CHOOSER (d), "liste_vols.txt");
  gtk_file_chooser_set_do_overwrite_confirmation (GTK_FILE_CHOOSER (d), TRUE);
  if (gtk_dialog_run (GTK_DIALOG (d)) == GTK_RESPONSE_ACCEPT)
    {
      char *nom = gtk_file_chooser_get_filename (GTK_FILE_CHOOSER (d));
      GString *s = g_string_new ("CARTHAGE AIRWAYS - LISTE DES VOLS\n\n");
      GArray *t = charger_vols ();
      guint i;

      for (i = 0; i < t->len; i++)
        {
          Vol *v = &g_array_index (t, Vol, i);
          g_string_append_printf (s,
            "%s | %s -> %s | %s | %s-%s | %s | %d/%d passagers | %s\n",
            v->id, v->depart, v->destination, v->date, v->hdep, v->harr,
            v->avion, v->passagers, v->capacite,
            est_annule (v->id) ? "Annulé" : "Programmé");
        }
      if (g_file_set_contents (nom, s->str, -1, NULL))
        statut ("Liste exportée.");
      else
        message (win_admin, GTK_MESSAGE_ERROR, "Échec de l'exportation.");
      g_array_free (t, TRUE);
      g_string_free (s, TRUE);
      g_free (nom);
    }
  gtk_widget_destroy (d);
}


/* ===================== Passager ===================== */

static void
indication (const char *s)
{
  gtk_label_set_text (GTK_LABEL (lookup_widget (win_passager, "pass_hint")), s);
}

static void
chercher_passager (void)
{
  char *dep = g_strstrip (g_strdup (texte (win_passager, "entry_rech_depart")));
  char *dest = g_strstrip (g_strdup (texte (win_passager, "entry_rech_destination")));
  char *date = g_strstrip (g_strdup (texte (win_passager, "entry_rech_date")));
  int n = remplir (win_passager, "tree_passager", NULL, dep, dest, date);
  char s[64];

  g_snprintf (s, sizeof s, n ? "%d vol(s) trouvé(s)." : "Aucun vol trouvé.", n);
  indication (s);
  g_free (dep);
  g_free (dest);
  g_free (date);
}

void
vols_on_btn_retour_passager_clicked         (GtkButton       *button,
                                        gpointer         user_data)
{
  retour_menu_vols (win_passager, NULL, NULL);
}


void
vols_on_btn_rechercher_passager_clicked     (GtkButton       *button,
                                        gpointer         user_data)
{
  chercher_passager ();
}


void
vols_on_btn_effacer_recherche_clicked       (GtkButton       *button,
                                        gpointer         user_data)
{
  mettre (win_passager, "entry_rech_depart", "");
  mettre (win_passager, "entry_rech_destination", "");
  mettre (win_passager, "entry_rech_date", "");
  chercher_passager ();
}


void
vols_on_btn_details_passager_clicked        (GtkButton       *button,
                                        gpointer         user_data)
{
  GtkTreeView *tree = GTK_TREE_VIEW (lookup_widget (win_passager, "tree_passager"));
  char id[20];
  GArray *t;
  int i;

  if (!id_tableau (tree, id, sizeof id))
    {
      message (win_passager, GTK_MESSAGE_WARNING, "Sélectionnez d'abord un vol.");
      return;
    }
  t = charger_vols ();
  i = trouver_vol (t, id);
  if (i >= 0)
    afficher_details (win_passager, &g_array_index (t, Vol, i), FALSE);
  g_array_free (t, TRUE);
}


void
vols_on_btn_actualiser_passager_clicked     (GtkButton       *button,
                                        gpointer         user_data)
{
  chercher_passager ();
}

/* ===================== Integration : ouverture depuis un menu ===================== */

static gboolean
retour_menu_vols (GtkWidget *w, GdkEvent *e, gpointer data)
{
  GtkWidget *menu = win_accueil;
  gtk_widget_destroy (w);
  gtk_widget_show (menu);
  return TRUE;
}

void
vols_ouvrir (GtkWidget *menu, int admin)
{
  GtkWidget *a = fond_appliquer (create_window_admin ());
  GtkWidget *p = fond_appliquer (create_window_passager ());
  GtkWidget *accueil = fond_appliquer (create_window_accueil ());   /* requise par init_application */

  g_object_set_data (G_OBJECT (a), "voile", GINT_TO_POINTER (1));
  g_object_set_data (G_OBJECT (p), "voile", GINT_TO_POINTER (1));
  init_application (accueil, a, p);
  g_signal_handlers_disconnect_by_func (accueil, G_CALLBACK (gtk_main_quit), NULL);
  gtk_widget_destroy (accueil);
  win_accueil = menu;
  g_signal_handlers_disconnect_by_func (a, G_CALLBACK (fermer_espace), NULL);
  g_signal_handlers_disconnect_by_func (p, G_CALLBACK (fermer_espace), NULL);
  g_signal_connect (a, "delete-event", G_CALLBACK (retour_menu_vols), NULL);
  g_signal_connect (p, "delete-event", G_CALLBACK (retour_menu_vols), NULL);

  gtk_widget_destroy (admin ? p : a);
  if (admin)
    {
      actualiser_admin ();
      vider_formulaire ();
      gtk_widget_show (a);
    }
  else
    {
      vols_on_btn_effacer_recherche_clicked (GTK_BUTTON (lookup_widget (p,
                                        "btn_effacer_recherche")), NULL);
      gtk_widget_show (p);
    }
  gtk_widget_hide (menu);
}
