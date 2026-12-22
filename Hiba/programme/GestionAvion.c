#include <stdio.h>          
#include <string.h>         
#include "GestionAvion.h"   



int dateValide(Date d)                          
{
    if (d.annee < 1990 || d.annee > 2100)       
        return 0;                               
    if (d.mois < 1 || d.mois > 12)              
        return 0;
    if (d.jour < 1 || d.jour > 31)              
        return 0;
    return 1;                                   
}

int comparerDates(Date d1, Date d2)
{
    int n1 = d1.annee * 10000 + d1.mois * 100 + d1.jour;   
    int n2 = d2.annee * 10000 + d2.mois * 100 + d2.jour;   
    if (n1 < n2)                                                               
        return -1;
    if (n1 > n2)                                
        return 1;
    return 0;                                   
}

int etatValide(char *etat)                      
{
    if (strcmp(etat, "Operationnel") == 0)      
        return 1;
    if (strcmp(etat, "En_Maintenance") == 0)
        return 1;
    if (strcmp(etat, "Hors_Service") == 0)
        return 1;
    return 0;                                   
}

int controleSaisie(Avion a)
{
    if (strlen(a.id) == 0)                      
        return 0;
    if (strlen(a.immatriculation) == 0)
        return 0;
    if (strlen(a.modele) == 0)
        return 0;
    if (strlen(a.constructeur) == 0)
        return 0;
    if (a.capaciteMax < 1 || a.capaciteMax > 900)            
        return 0;
    if (a.placesReservees < 0 || a.placesReservees > a.capaciteMax)   
        return 0;
    if (a.anneeService < 1980 || a.anneeService > 2026)
        return 0;
    if (etatValide(a.etat) == 0)                
        return 0;
    if (dateValide(a.derniereRevision) == 0)
        return 0;
    if (dateValide(a.prochaineEcheance) == 0)
        return 0;
    if (comparerDates(a.prochaineEcheance, a.derniereRevision) <= 0)  
        return 0;
    if (a.heuresVol < 0)
        return 0;
    return 1;                                   
}

int calculerPlacesDispo(Avion a)
{
    return a.capaciteMax - a.placesReservees;   
}

int chargerAvions(char *fichier, Avion tab[], int max)
{
    FILE *f;                                    
    int n = 0;                                  
    f = fopen(fichier, "r");                  
    if (f == NULL)                              
        return 0;                              
    while (n < max && fscanf(f, "%s %s %s %s %d %d %d %s %d %d %d %d %d %d %d",
                             tab[n].id, tab[n].immatriculation, tab[n].modele,
                             tab[n].constructeur, &tab[n].capaciteMax,
                             &tab[n].placesReservees, &tab[n].anneeService,
                             tab[n].etat,
                             &tab[n].derniereRevision.jour, &tab[n].derniereRevision.mois,
                             &tab[n].derniereRevision.annee,
                             &tab[n].prochaineEcheance.jour, &tab[n].prochaineEcheance.mois,
                             &tab[n].prochaineEcheance.annee,
                             &tab[n].heuresVol) == 15)
    {   
        n++;                                    
    }
    fclose(f);                                  
    return n;                                  
}

int sauvegarderAvions(char *fichier, Avion tab[], int n)
{
    FILE *f;
    int i;
    f = fopen(fichier, "w");                    
    if (f == NULL)                              
        return 0;
    for (i = 0; i < n; i++)                     
    {
        fprintf(f, "%s %s %s %s %d %d %d %s %d %d %d %d %d %d %d\n",
                tab[i].id, tab[i].immatriculation, tab[i].modele,
                tab[i].constructeur, tab[i].capaciteMax,
                tab[i].placesReservees, tab[i].anneeService,
                tab[i].etat,
                tab[i].derniereRevision.jour, tab[i].derniereRevision.mois,
                tab[i].derniereRevision.annee,
                tab[i].prochaineEcheance.jour, tab[i].prochaineEcheance.mois,
                tab[i].prochaineEcheance.annee,
                tab[i].heuresVol);              
    }
    fclose(f);
    return 1;
}



int ajouterAvion(char *fichier, Avion a)
{
    Avion tab[MAX_AVIONS];                     
    int n, i;
    if (controleSaisie(a) == 0)                 
        return -1;
    n = chargerAvions(fichier, tab, MAX_AVIONS);
    if (n >= MAX_AVIONS)                        
        return -2;
    for (i = 0; i < n; i++)                     
    {
        if (strcmp(tab[i].id, a.id) == 0)       
            return 0;
        if (strcmp(tab[i].immatriculation, a.immatriculation) == 0)  
            return 0;
    }
    tab[n] = a;                                 
    n++;                                       
    sauvegarderAvions(fichier, tab, n);           
    return 1;                                   
}

int modifierAvion(char *fichier, char *id, Avion nouveau)
{
    Avion tab[MAX_AVIONS];
    int n, i, pos = -1;                         
    n = chargerAvions(fichier, tab, MAX_AVIONS);
    for (i = 0; i < n; i++)                     
    {
        if (strcmp(tab[i].id, id) == 0)
            pos = i;
    }
    if (pos == -1)                              
        return 0;
    strcpy(nouveau.id, id);                     
    if (controleSaisie(nouveau) == 0)
        return -1;
    for (i = 0; i < n; i++)                     
    {
        if (i != pos && strcmp(tab[i].immatriculation, nouveau.immatriculation) == 0)
            return -2;                          
    }
    tab[pos] = nouveau;                         
    sauvegarderAvions(fichier, tab, n);
    return 1;
}

int supprimerAvion(char *fichier, char *id)
{
    Avion tab[MAX_AVIONS];
    int n, i, pos = -1;
    n = chargerAvions(fichier, tab, MAX_AVIONS);
    for (i = 0; i < n; i++)
    {
        if (strcmp(tab[i].id, id) == 0)
            pos = i;
    }
    if (pos == -1)
        return 0;                               
    for (i = pos; i < n - 1; i++)               
        tab[i] = tab[i + 1];                    
    n--;                                        
    sauvegarderAvions(fichier, tab, n);
    return 1;
}

Avion rechercherAvion(char *fichier, char *id)
{
    Avion tab[MAX_AVIONS];
    Avion vide;                                 
    int n, i;
    strcpy(vide.id, "");                        
    n = chargerAvions(fichier, tab, MAX_AVIONS);
    for (i = 0; i < n; i++)
    {
        if (strcmp(tab[i].id, id) == 0)
            return tab[i];                      
    }
    return vide;                                
}

int rechercherParCritere(char *fichier, Avion res[], int critere, char *valeur)
{
    Avion tab[MAX_AVIONS];
    int n, i, nb = 0;                           
    int trouve;                                 
    n = chargerAvions(fichier, tab, MAX_AVIONS);
    for (i = 0; i < n; i++)
    {
        trouve = 0;
        if (critere == 0 && strstr(tab[i].immatriculation, valeur) != NULL)   
            trouve = 1;
        if (critere == 1 && strstr(tab[i].modele, valeur) != NULL)
            trouve = 1;
        if (critere == 2 && strstr(tab[i].constructeur, valeur) != NULL)
            trouve = 1;
        if (critere == 3 && strstr(tab[i].etat, valeur) != NULL)
            trouve = 1;
        if (trouve == 1)
        {
            res[nb] = tab[i];                   
            nb++;
        }
    }
    return nb;
}

int filtrerAvions(char *fichier, Avion res[], char *etat, int capaciteMin, int seulementDispo)
{
    Avion tab[MAX_AVIONS];
    int n, i, nb = 0;
    int ok;                                     
    n = chargerAvions(fichier, tab, MAX_AVIONS);
    for (i = 0; i < n; i++)
    {
        ok = 1;                                 
        if (strcmp(etat, "Tous") != 0 && strcmp(tab[i].etat, etat) != 0)   
            ok = 0;
        if (tab[i].capaciteMax < capaciteMin)   
            ok = 0;
        if (seulementDispo == 1 && calculerPlacesDispo(tab[i]) <= 0)   
            ok = 0;
        if (ok == 1)
        {
            res[nb] = tab[i];
            nb++;
        }
    }
    return nb;
}


int enMinutes(int heure, int minute)
{
    return heure * 60 + minute;                
}

int chevauche(Creneau c1, Creneau c2)
{
    int debut1, fin1, debut2, fin2;
    if (comparerDates(c1.date, c2.date) != 0)   
        return 0;
    debut1 = enMinutes(c1.heureDep, c1.minDep); 
    fin1 = enMinutes(c1.heureArr, c1.minArr);
    debut2 = enMinutes(c2.heureDep, c2.minDep);
    fin2 = enMinutes(c2.heureArr, c2.minArr);
    if (debut1 < fin2 && debut2 < fin1)         
        return 1;
    return 0;
}

int estDisponible(char *fichierCreneaux, char *idAvion, Creneau c)
{
    Creneau tab[MAX_CRENEAUX];
    FILE *f;
    int n = 0, i;
    f = fopen(fichierCreneaux, "r");
    if (f == NULL)                            
        return 1;
    while (n < MAX_CRENEAUX && fscanf(f, "%s %d %d %d %d %d %d %d",
                                      tab[n].idAvion, &tab[n].date.jour, &tab[n].date.mois,
                                      &tab[n].date.annee, &tab[n].heureDep, &tab[n].minDep,
                                      &tab[n].heureArr, &tab[n].minArr) == 8)
        n++;                                    
    fclose(f);
    for (i = 0; i < n; i++)
    {
        if (strcmp(tab[i].idAvion, idAvion) == 0 && chevauche(tab[i], c) == 1)
            return 0;                         
    }
    return 1;                                   
}

int rechercherAvionsDisponibles(char *fichierAvions, char *fichierCreneaux, Creneau c, int passagers, Avion res[])
{
    Avion tab[MAX_AVIONS];
    int n, i, nb = 0;
    n = chargerAvions(fichierAvions, tab, MAX_AVIONS);
    for (i = 0; i < n; i++)
    {
        if (peutEtreAffecte(tab[i]) == 1                       
            && tab[i].capaciteMax >= passagers              
            && estDisponible(fichierCreneaux, tab[i].id, c) == 1)   
        {
            res[nb] = tab[i];
            nb++;
        }
    }
    return nb;
}

int selectionnerAvion(char *fichierAvions, char *fichierCreneaux, char *id, Creneau c, int passagers)
{
    Avion a;
    FILE *f;
    a = rechercherAvion(fichierAvions, id);     
    if (strlen(a.id) == 0)
        return 0;                               
    if (peutEtreAffecte(a) == 0)
        return -1;                              
    if (a.capaciteMax < passagers)
        return -2;                              
    if (estDisponible(fichierCreneaux, id, c) == 0)
        return -3;                              
    f = fopen(fichierCreneaux, "a");          
    if (f == NULL)
        return 0;
    fprintf(f, "%s %d %d %d %d %d %d %d\n", id, c.date.jour, c.date.mois, c.date.annee,
            c.heureDep, c.minDep, c.heureArr, c.minArr);   
    fclose(f);
    return 1;
}


int peutEtreAffecte(Avion a)
{
    if (strcmp(a.etat, "Operationnel") == 0)    
        return 1;
    return 0;
}

int verifierMaintenance(char *fichier, char *id, Date aujourdhui)
{
    Avion tab[MAX_AVIONS];
    int n, i;
    n = chargerAvions(fichier, tab, MAX_AVIONS);
    for (i = 0; i < n; i++)
    {
        if (strcmp(tab[i].id, id) == 0)        
        {
            if (comparerDates(tab[i].prochaineEcheance, aujourdhui) <= 0   
                && strcmp(tab[i].etat, "Operationnel") == 0)
            {
                strcpy(tab[i].etat, "En_Maintenance");   
                sauvegarderAvions(fichier, tab, n);
                return 1;                       
            }
            return 0;                          
        }
    }
    return -1;                                 
}

int finMaintenance(char *fichier, char *id, Date revision, Date echeance)
{
    Avion tab[MAX_AVIONS];
    int n, i;
    if (dateValide(revision) == 0 || dateValide(echeance) == 0)
        return -1;                              
    if (comparerDates(echeance, revision) <= 0)
        return -1;                              
    n = chargerAvions(fichier, tab, MAX_AVIONS);
    for (i = 0; i < n; i++)
    {
        if (strcmp(tab[i].id, id) == 0)
        {
            tab[i].derniereRevision = revision; 
            tab[i].prochaineEcheance = echeance;
            strcpy(tab[i].etat, "Operationnel");
            sauvegarderAvions(fichier, tab, n);
            return 1;
        }
    }
    return 0;
}

int ajouterHeuresVol(char *fichier, char *id, int heures)
{
    Avion tab[MAX_AVIONS];
    int n, i;
    if (heures < 0)
        return -1;
    n = chargerAvions(fichier, tab, MAX_AVIONS);
    for (i = 0; i < n; i++)
    {
        if (strcmp(tab[i].id, id) == 0)
        {
            tab[i].heuresVol = tab[i].heuresVol + heures;   
            sauvegarderAvions(fichier, tab, n);
            return tab[i].heuresVol;            
        }
    }
    return -1;
}



int chargerInterventions(char *fichier, Intervention tab[], int max)
{
    FILE *f;
    int n = 0;
    f = fopen(fichier, "r");
    if (f == NULL)
        return 0;
    while (n < max && fscanf(f, "%s %d %d %d %s %d %f",
                             tab[n].idAvion, &tab[n].date.jour, &tab[n].date.mois,
                             &tab[n].date.annee, tab[n].type, &tab[n].duree,
                             &tab[n].cout) == 7)   
        n++;
    fclose(f);
    return n;
}

int sauvegarderInterventions(char *fichier, Intervention tab[], int n)
{
    FILE *f;
    int i;
    f = fopen(fichier, "w");
    if (f == NULL)
        return 0;
    for (i = 0; i < n; i++)
        fprintf(f, "%s %d %d %d %s %d %.2f\n", tab[i].idAvion, tab[i].date.jour,
                tab[i].date.mois, tab[i].date.annee, tab[i].type, tab[i].duree,
                tab[i].cout);                   
    fclose(f);
    return 1;
}

int ajouterIntervention(char *fichier, Intervention it)
{
    Intervention tab[MAX_INTERVENTIONS];
    int n;
    if (strlen(it.idAvion) == 0 || strlen(it.type) == 0)   
        return -1;
    if (dateValide(it.date) == 0)
        return -1;
    if (it.duree <= 0 || it.cout < 0)           
        return -1;
    n = chargerInterventions(fichier, tab, MAX_INTERVENTIONS);
    if (n >= MAX_INTERVENTIONS)
        return -1;
    tab[n] = it;
    n++;
    sauvegarderInterventions(fichier, tab, n);
    return 1;
}

int supprimerIntervention(char *fichier, char *idAvion, Date d, char *type)
{
    Intervention tab[MAX_INTERVENTIONS];
    int n, i, pos = -1;
    n = chargerInterventions(fichier, tab, MAX_INTERVENTIONS);
    for (i = 0; i < n; i++)
    {
        if (strcmp(tab[i].idAvion, idAvion) == 0 && comparerDates(tab[i].date, d) == 0
            && strcmp(tab[i].type, type) == 0)  
            pos = i;
    }
    if (pos == -1)
        return 0;
    for (i = pos; i < n - 1; i++)
        tab[i] = tab[i + 1];                   
    n--;
    sauvegarderInterventions(fichier, tab, n);
    return 1;
}

int historiqueAvion(char *fichier, char *idAvion, Intervention res[])
{
    Intervention tab[MAX_INTERVENTIONS];
    int n, i, nb = 0;
    n = chargerInterventions(fichier, tab, MAX_INTERVENTIONS);
    for (i = 0; i < n; i++)
    {
        if (strcmp(tab[i].idAvion, idAvion) == 0)   
        {
            res[nb] = tab[i];
            nb++;
        }
    }
    return nb;
}

float totalCout(Intervention tab[], int n)
{
    float somme = 0;                            
    int i;
    for (i = 0; i < n; i++)
        somme = somme + tab[i].cout;           
    return somme;
}

int totalDuree(Intervention tab[], int n)
{
    int somme = 0;
    int i;
    for (i = 0; i < n; i++)
        somme = somme + tab[i].duree;
    return somme;
}
