#ifndef PASSAGER_H
#define PASSAGER_H


typedef struct {
    int j, m, a;
} DDN;

typedef struct {
    char id[20];                 
    char nom[30];
    char prenom[30];
    DDN  ddn;                    
    char sexe[10];
    char nationalite[30];
    char email[50];
    char telephone[20];
    char adresse[100];

    int assistance_pmr;
    int newsletter;

    int compte_bloque;           
    char motif_blocage[100];

    int points;
    char niveau[20];            
    int nb_reservations;
    int nb_vols;
} passager;


int ajouter(char *filename, passager p);
int modifier(char *filename, char *id, passager nouv);
int supprimer(char *filename, char *id);
passager chercher(char *filename, char *id);


int trier_croissant(char *filename);
int trier_decroissant(char *filename);


int modifier_coordonnees(char *filename, char *id, char *email, char *telephone, char *adresse);


int bloquer_compte(char *filename, char *id, char *motif);
int reactiver_compte(char *filename, char *id);
int verifier_acces(char *filename, char *id);


int  calculer_points(float prix_billet);
void mettre_a_jour_niveau(passager *p);
int  ajouter_points_vol(char *filename, char *id, float prix_billet);


int ajouter_reservation(char *filename, char *id);
int ajouter_vol(char *filename, char *id);


int statistiques_age(char *filename, char *fichier_resultat);
int statistiques_fidelite(char *filename, char *fichier_resultat);
int classement_passagers(char *filename, char *fichier_resultat, int critere, int top);

#endif
