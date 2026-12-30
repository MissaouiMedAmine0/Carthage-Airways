#include <stdio.h>
#include <string.h>
#include <time.h>
#include "passager.h"


void ecrire_passager(FILE *f, passager p)
{
    fprintf(f, "%s %s %s %d %d %d %s %s %s %s %s %d %d %d %s %d %s %d %d\n",
            p.id, p.nom, p.prenom,
            p.ddn.j, p.ddn.m, p.ddn.a,
            p.sexe, p.nationalite, p.email, p.telephone, p.adresse,
            p.assistance_pmr, p.newsletter, p.compte_bloque,
            p.motif_blocage, p.points, p.niveau,
            p.nb_reservations, p.nb_vols);
}


int lire_passager(FILE *f, passager *p)
{
    int n;

    n = fscanf(f, "%s %s %s %d %d %d %s %s %s %s %s %d %d %d %s %d %s %d %d",
               p->id, p->nom, p->prenom,
               &p->ddn.j, &p->ddn.m, &p->ddn.a,
               p->sexe, p->nationalite, p->email, p->telephone, p->adresse,
               &p->assistance_pmr, &p->newsletter, &p->compte_bloque,
               p->motif_blocage, &p->points, p->niveau,
               &p->nb_reservations, &p->nb_vols);

    if (n == 19)
        return 1;
    return 0;
}


int ajouter(char *filename, passager p)
{
    FILE *f;
    passager q;

    
    q = chercher(filename, p.id);
    if (strcmp(q.id, "") != 0)
    {
        printf("Erreur : ce passager existe deja\n");
        return 0;
    }

    f = fopen(filename, "a");          
    if (f == NULL)
        return -1;

    ecrire_passager(f, p);
    fclose(f);
    printf("Passager ajoute\n");
    return 1;
}

passager chercher(char *filename, char *id)
{
    FILE *f;
    passager q;

    f = fopen(filename, "r");
    if (f != NULL)
    {
        while (lire_passager(f, &q) == 1)
        {
            if (strcmp(q.id, id) == 0)
            {
                fclose(f);
                return q;               
            }
        }
        fclose(f);
    }

    strcpy(q.id, "");                   
    return q;
}


int modifier(char *filename, char *id, passager nouv)
{
    FILE *f, *temp;
    passager q;
    int trouve = 0;

    f = fopen(filename, "r");
    temp = fopen("temp.txt", "w");
    if (f == NULL || temp == NULL)
        return -1;

    while (lire_passager(f, &q) == 1)
    {
        if (strcmp(q.id, id) == 0)
        {
            ecrire_passager(temp, nouv);
            trouve = 1;
        }
        else
            ecrire_passager(temp, q);
    }
    fclose(f);
    fclose(temp);

    remove(filename);                   
    rename("temp.txt", filename);       

    if (trouve == 1)
        printf("Passager modifie\n");
    else
        printf("Passager introuvable\n");
    return trouve;
}


int supprimer(char *filename, char *id)
{
    FILE *f, *temp;
    passager q;
    int trouve = 0;

    f = fopen(filename, "r");
    temp = fopen("temp.txt", "w");
    if (f == NULL || temp == NULL)
        return -1;

    while (lire_passager(f, &q) == 1)
    {
        if (strcmp(q.id, id) == 0)
            trouve = 1;                 
        else
            ecrire_passager(temp, q);
    }
    fclose(f);
    fclose(temp);

    remove(filename);
    rename("temp.txt", filename);

    if (trouve == 1)
        printf("Passager supprime\n");
    else
        printf("Passager introuvable\n");
    return trouve;
}


int trier_croissant(char *filename)
{
    FILE *f;
    passager t[100], temp;
    int n = 0, i, j;

    f = fopen(filename, "r");
    if (f == NULL)
        return -1;
    while (n < 100 && lire_passager(f, &t[n]) == 1)
        n++;
    fclose(f);

    for (i = 0; i < n - 1; i++)
        for (j = 0; j < n - 1 - i; j++)
            if (strcmp(t[j].nom, t[j + 1].nom) > 0)     /* A avant B */
            {
                temp = t[j];
                t[j] = t[j + 1];
                t[j + 1] = temp;
            }

    f = fopen(filename, "w");
    for (i = 0; i < n; i++)
        ecrire_passager(f, t[i]);
    fclose(f);

    printf("Tri croissant effectue\n");
    return 1;
}

int trier_decroissant(char *filename)
{
    FILE *f;
    passager t[100], temp;
    int n = 0, i, j;

    f = fopen(filename, "r");
    if (f == NULL)
        return -1;
    while (n < 100 && lire_passager(f, &t[n]) == 1)
        n++;
    fclose(f);

    for (i = 0; i < n - 1; i++)
        for (j = 0; j < n - 1 - i; j++)
            if (strcmp(t[j].nom, t[j + 1].nom) < 0)     
            {
                temp = t[j];
                t[j] = t[j + 1];
                t[j + 1] = temp;
            }

    f = fopen(filename, "w");
    for (i = 0; i < n; i++)
        ecrire_passager(f, t[i]);
    fclose(f);

    printf("Tri decroissant effectue\n");
    return 1;
}


int modifier_coordonnees(char *filename, char *id, char *email, char *telephone, char *adresse)
{
    FILE *f, *temp;
    passager q;
    int trouve = 0;

    f = fopen(filename, "r");
    temp = fopen("temp.txt", "w");
    if (f == NULL || temp == NULL)
        return -1;

    while (lire_passager(f, &q) == 1)
    {
        if (strcmp(q.id, id) == 0)
        {
            strcpy(q.email, email);
            strcpy(q.telephone, telephone);
            strcpy(q.adresse, adresse);
            trouve = 1;
        }
        ecrire_passager(temp, q);       
    }
    fclose(f);
    fclose(temp);

    remove(filename);
    rename("temp.txt", filename);

    if (trouve == 1)
        printf("Coordonnees mises a jour\n");
    else
        printf("Passager introuvable\n");
    return trouve;
}


int bloquer_compte(char *filename, char *id, char *motif)
{
    FILE *f, *temp;
    passager q;
    int trouve = 0;

    f = fopen(filename, "r");
    temp = fopen("temp.txt", "w");
    if (f == NULL || temp == NULL)
        return -1;

    while (lire_passager(f, &q) == 1)
    {
        if (strcmp(q.id, id) == 0)
        {
            q.compte_bloque = 1;
            strcpy(q.motif_blocage, motif);
            trouve = 1;
        }
        ecrire_passager(temp, q);
    }
    fclose(f);
    fclose(temp);

    remove(filename);
    rename("temp.txt", filename);

    if (trouve == 1)
        printf("Compte bloque\n");
    else
        printf("Passager introuvable\n");
    return trouve;
}

int reactiver_compte(char *filename, char *id)
{
    FILE *f, *temp;
    passager q;
    int trouve = 0;

    f = fopen(filename, "r");
    temp = fopen("temp.txt", "w");
    if (f == NULL || temp == NULL)
        return -1;

    while (lire_passager(f, &q) == 1)
    {
        if (strcmp(q.id, id) == 0)
        {
            q.compte_bloque = 0;
            strcpy(q.motif_blocage, "aucun");
            trouve = 1;
        }
        ecrire_passager(temp, q);
    }
    fclose(f);
    fclose(temp);

    remove(filename);
    rename("temp.txt", filename);

    if (trouve == 1)
        printf("Compte reactive\n");
    else
        printf("Passager introuvable\n");
    return trouve;
}


int verifier_acces(char *filename, char *id)
{
    passager q;

    q = chercher(filename, id);
    if (strcmp(q.id, "") == 0)
    {
        printf("Passager introuvable\n");
        return -1;
    }
    if (q.compte_bloque == 1)
    {
        printf("Compte bloque. Motif : %s\n", q.motif_blocage);
        return 0;
    }
    printf("Acces autorise\n");
    return 1;
}




int calculer_points(float prix_billet)
{
    return (int)(prix_billet / 10);
}


void mettre_a_jour_niveau(passager *p)
{
    if (p->points < 100)
        strcpy(p->niveau, "Standard");
    else if (p->points < 300)
        strcpy(p->niveau, "Silver");
    else if (p->points < 600)
        strcpy(p->niveau, "Gold");
    else
        strcpy(p->niveau, "Platinum");
}


int ajouter_points_vol(char *filename, char *id, float prix_billet)
{
    FILE *f, *temp;
    passager q;
    int trouve = 0;

    f = fopen(filename, "r");
    temp = fopen("temp.txt", "w");
    if (f == NULL || temp == NULL)
        return -1;

    while (lire_passager(f, &q) == 1)
    {
        if (strcmp(q.id, id) == 0)
        {
            q.points = q.points + calculer_points(prix_billet);
            mettre_a_jour_niveau(&q);
            trouve = 1;
        }
        ecrire_passager(temp, q);
    }
    fclose(f);
    fclose(temp);

    remove(filename);
    rename("temp.txt", filename);

    if (trouve == 1)
        printf("Points ajoutes\n");
    else
        printf("Passager introuvable\n");
    return trouve;
}

int ajouter_reservation(char *filename, char *id)
{
    FILE *f, *temp;
    passager q;
    int trouve = 0;

    f = fopen(filename, "r");
    temp = fopen("temp.txt", "w");
    if (f == NULL || temp == NULL)
        return -1;

    while (lire_passager(f, &q) == 1)
    {
        if (strcmp(q.id, id) == 0)
        {
            q.nb_reservations = q.nb_reservations + 1;
            trouve = 1;
        }
        ecrire_passager(temp, q);
    }
    fclose(f);
    fclose(temp);

    remove(filename);
    rename("temp.txt", filename);

    if (trouve == 1)
        printf("Reservation comptee\n");
    else
        printf("Passager introuvable\n");
    return trouve;
}

int ajouter_vol(char *filename, char *id)
{
    FILE *f, *temp;
    passager q;
    int trouve = 0;

    f = fopen(filename, "r");
    temp = fopen("temp.txt", "w");
    if (f == NULL || temp == NULL)
        return -1;

    while (lire_passager(f, &q) == 1)
    {
        if (strcmp(q.id, id) == 0)
        {
            q.nb_vols = q.nb_vols + 1;
            trouve = 1;
        }
        ecrire_passager(temp, q);
    }
    fclose(f);
    fclose(temp);

    remove(filename);
    rename("temp.txt", filename);

    if (trouve == 1)
        printf("Vol compte\n");
    else
        printf("Passager introuvable\n");
    return trouve;
}


int classement_passagers(char *filename, char *fichier_resultat, int critere, int top)
{
    FILE *f, *res;
    passager t[100], temp;
    time_t temps;
    struct tm *d;
    int annee, n = 0, i, j, a, b, age;
    char *tranche;

    if (critere < 1 || critere > 4)
        return 0;

    temps = time(NULL);
    d = localtime(&temps);
    annee = d->tm_year + 1900;

    
    f = fopen(filename, "r");
    if (f == NULL)
        return -1;
    while (n < 100 && lire_passager(f, &t[n]) == 1)
        n++;
    fclose(f);

    for (i = 0; i < n - 1; i++)
        for (j = 0; j < n - 1 - i; j++)
        {
            if (critere == 1)
            {
                a = annee - t[j].ddn.a;
                b = annee - t[j + 1].ddn.a;
            }
            else if (critere == 2)
            {
                a = t[j].points;
                b = t[j + 1].points;
            }
            else if (critere == 3)
            {
                a = t[j].nb_reservations;
                b = t[j + 1].nb_reservations;
            }
            else
            {
                a = t[j].nb_vols;
                b = t[j + 1].nb_vols;
            }

           
            if ((critere == 1 && a > b) || (critere != 1 && a < b))
            {
                temp = t[j];
                t[j] = t[j + 1];
                t[j + 1] = temp;
            }
        }

    res = fopen(fichier_resultat, "w");
    if (res == NULL)
        return -1;

    if (top > n)
        top = n;

    for (i = 0; i < top; i++)
    {
        if (critere == 1)
        {
            age = annee - t[i].ddn.a;
            if (age < 18)
                tranche = "Moins de 18 ans";
            else if (age <= 30)
                tranche = "18 - 30 ans";
            else if (age <= 45)
                tranche = "31 - 45 ans";
            else if (age <= 60)
                tranche = "46 - 60 ans";
            else
                tranche = "Plus de 60 ans";
            fprintf(res, "%s;%s %s;%d\n", tranche, t[i].nom, t[i].prenom, age);
        }
        else if (critere == 2)
            fprintf(res, "%s;%s %s;%d\n", t[i].niveau, t[i].nom, t[i].prenom, t[i].points);
        else if (critere == 3)
            fprintf(res, "%d;%s %s;%d\n", i + 1, t[i].nom, t[i].prenom, t[i].nb_reservations);
        else
            fprintf(res, "%d;%s %s;%d\n", i + 1, t[i].nom, t[i].prenom, t[i].nb_vols);
    }
    fclose(res);
    return 1;
}


int statistiques_age(char *filename, char *fichier_resultat)
{
    return classement_passagers(filename, fichier_resultat, 1, 100);
}


int statistiques_fidelite(char *filename, char *fichier_resultat)
{
    return classement_passagers(filename, fichier_resultat, 2, 100);
}
