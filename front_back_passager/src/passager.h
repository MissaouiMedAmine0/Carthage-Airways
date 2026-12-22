#ifndef PASSAGER_H
#define PASSAGER_H

#define MAX_PASSAGERS 500
#define F_PASSAGERS   "passagers.txt"
#define F_RESERV      "reservations.txt"

typedef struct {
    char id[20], nom[30], prenom[30];
    int  jour, mois, annee;
    char sexe[10], nationalite[30];
    char email[50], tel[20], adresse[100];
    int  pmr, newsletter;
    int  points, bloque;
    char motif[100];
} Passager;

extern char passager_connecte[20];

int  charger_tous(Passager *t, int max);
int  sauver_tous(Passager *t, int n);

int  ajouter_passager(Passager p);
int  modifier_passager(char *id, Passager n);
int  supprimer_passager(char *id);
int  chercher_passager(char *id, Passager *p);

int  filtrer(Passager *t, int n, const char *crit, int bloques_seuls, Passager *r);
void trier_par_nom(Passager *t, int n, int croissant);

int  date_valide(int j, int m, int a);
int  age_passager(Passager p);

const char *niveau_fidelite(int points);
int         remise(int points);
void        ajouter_points(char *id, float montant_dt);

int  bloquer(char *id, char *motif);
int  reactiver(char *id);
int  est_bloque(char *id, char *motif_out);

void stats_passagers(int age[5], int niv[4]);
int  nb_reservations(char *id);
#endif
