#include <stdio.h>
#include <string.h>
#include "personnel.h"

int ajouterPersonnel(Personnel p)
{
    FILE *f;
    int i;

    f = fopen(FICHIER_PERSONNEL, "a");

    if (f == NULL)
        return 0;

    for (i = 0; i < NB_CHAMPS; i++)
    {
        fprintf(f, "%s", p.champs[i]);

        if (i < NB_CHAMPS - 1)
            fprintf(f, "\t");
        else
            fprintf(f, "\n");
    }

    if (ferror(f))
    {
        fclose(f);
        return 0;
    }

    return fclose(f) == 0;
}

int chargerPersonnel(Personnel tab[], int capacite)
{
    FILE *f;
    char ligne[NB_CHAMPS * TAILLE_CHAMP + 2];
    char *debut, *fin;
    int n = 0, i;

    f = fopen(FICHIER_PERSONNEL, "r");

    if (f == NULL)
        return 0;

    while (n < capacite && fgets(ligne, sizeof(ligne), f))
    {
        ligne[strcspn(ligne, "\r\n")] = '\0';
        debut = ligne;

        for (i = 0; i < NB_CHAMPS; i++)
        {
            fin = strchr(debut, '\t');

            if (fin != NULL)
                *fin = '\0';

            snprintf(tab[n].champs[i], TAILLE_CHAMP,
                     "%s", debut);

            if (fin == NULL)
                break;

            debut = fin + 1;
        }

        if (i == NB_CHAMPS - 1)
            n++;
    }

    fclose(f);
    return n;
}

int supprimerPersonnel(const char *matricule)
{
    FILE *f, *temp;
    char ligne[NB_CHAMPS * TAILLE_CHAMP + 2];
    char *fin;
    int trouve = 0;

    f = fopen(FICHIER_PERSONNEL, "r");

    if (f == NULL)
        return -1;

    temp = fopen("personnel.tmp", "w");

    if (temp == NULL)
    {
        fclose(f);
        return -1;
    }

    while (fgets(ligne, sizeof(ligne), f))
    {
        fin = strchr(ligne, '\t');

        if (fin != NULL)
            *fin = '\0';

        if (strcmp(ligne, matricule) == 0)
        {
            trouve = 1;
        }
        else
        {
            if (fin != NULL)
                *fin = '\t';

            fputs(ligne, temp);
        }
    }

    if (ferror(f))
    {
        fclose(f);
        fclose(temp);
        remove("personnel.tmp");
        return -1;
    }

    fclose(f);

    if (fclose(temp) != 0)
    {
        remove("personnel.tmp");
        return -1;
    }

    if (rename("personnel.tmp", FICHIER_PERSONNEL) != 0)
    {
        remove("personnel.tmp");
        return -1;
    }

    return trouve;
}

int modifierPersonnel(const char *matriculeOriginal, Personnel nouveau)
{
    Personnel tab[1000];
    int n, i, trouve = 0;
    FILE *f;

    n = chargerPersonnel(tab, 1000);

    for (i = 0; i < n; i++)
    {
        if (strcmp(tab[i].champs[0], matriculeOriginal) == 0)
        {
            tab[i] = nouveau;
            trouve = 1;
            break;
        }
    }

    if (!trouve)
        return 0;

    f = fopen(FICHIER_PERSONNEL, "w");

    if (f == NULL)
        return 0;

    for (i = 0; i < n; i++)
    {
        int j;

        for (j = 0; j < NB_CHAMPS; j++)
        {
            fprintf(f, "%s", tab[i].champs[j]);

            if (j < NB_CHAMPS - 1)
                fprintf(f, "\t");
            else
                fprintf(f, "\n");
        }
    }

    return fclose(f) == 0;
}
