#ifndef PERSONNEL_H
#define PERSONNEL_H

#define NB_CHAMPS 16
#define TAILLE_CHAMP 256
#define FICHIER_PERSONNEL "personnel.txt"

typedef struct
{
    char champs[NB_CHAMPS][TAILLE_CHAMP];

} Personnel;

int ajouterPersonnel(Personnel p);
int chargerPersonnel(Personnel tab[], int capacite);
int supprimerPersonnel(const char *matricule);
int modifierPersonnel(const char *matriculeOriginal, Personnel nouveau);
#endif
