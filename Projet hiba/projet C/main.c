#include <stdio.h>          
#include "GestionAvion.h"   

#define FICHIER_AVIONS "avions.txt"            
#define FICHIER_CRENEAUX "creneaux.txt"         
#define FICHIER_HISTORIQUE "historique.txt"     



void afficherAvion(Avion a)                     
{
    printf("%s | %s | %s | %s | cap=%d | reserv=%d | dispo=%d | %s\n",
           a.id, a.immatriculation, a.modele, a.constructeur,
           a.capaciteMax, a.placesReservees, calculerPlacesDispo(a), a.etat);
    printf("     service=%d | revision=%02d/%02d/%d | echeance=%02d/%02d/%d | %d h de vol\n",a.anneeService, a.derniereRevision.jour, a.derniereRevision.mois,   a.derniereRevision.annee,   a.prochaineEcheance.jour, a.prochaineEcheance.mois, a.prochaineEcheance.annee,
           a.heuresVol);                        
}

void afficherListe(Avion tab[], int n)          
{
    int i;
    if (n == 0)                                                       
        printf("Aucun avion.\n");
    for (i = 0; i < n; i++)                     
        afficherAvion(tab[i]);
}



Date saisirDate(char *message)                  
{
    Date d;
    printf("%s (jour mois annee, ex : 18 11 2026) : ", message);
    scanf("%d %d %d", &d.jour, &d.mois, &d.annee);   
    return d;
}

Avion saisirAvion()                             
{
    Avion a;
    printf("Id (ex : AV001) : ");
    scanf("%s", a.id);                          
    printf("Immatriculation (ex : TS-IAA) : ");
    scanf("%s", a.immatriculation);
    printf("Modele (sans espace, ex : A320neo) : ");
    scanf("%s", a.modele);
    printf("Constructeur (ex : Airbus) : ");
    scanf("%s", a.constructeur);
    printf("Capacite max : ");
    scanf("%d", &a.capaciteMax);                
    printf("Places reservees : ");
    scanf("%d", &a.placesReservees);
    printf("Annee de mise en service : ");
    scanf("%d", &a.anneeService);
    printf("Etat (Operationnel / En_Maintenance / Hors_Service) : ");
    scanf("%s", a.etat);
    a.derniereRevision = saisirDate("Derniere revision");
    a.prochaineEcheance = saisirDate("Prochaine echeance");
    printf("Heures de vol cumulees : ");
    scanf("%d", &a.heuresVol);
    return a;
}

Creneau saisirCreneau()                         
{
    Creneau c;
    c.date = saisirDate("Date du vol");
    printf("Heure et minute de depart (ex : 8 30) : ");
    scanf("%d %d", &c.heureDep, &c.minDep);
    printf("Heure et minute d'arrivee (ex : 10 45) : ");
    scanf("%d %d", &c.heureArr, &c.minArr);
    return c;
}



void afficherMenu()                             
{
    printf("\n========== CARTHAGE AIRWAYS - GESTION DES AVIONS ==========\n");
    printf(" 1. Ajouter un avion\n");
    printf(" 2. Modifier un avion\n");
    printf(" 3. Supprimer un avion\n");
    printf(" 4. Rechercher un avion (par id)\n");
    printf(" 5. Rechercher par critere\n");
    printf(" 6. Filtrer (etat, capacite, places libres)\n");
    printf(" 7. Afficher tous les avions\n");
    printf(" 8. Avions disponibles sur un creneau\n");
    printf(" 9. Affecter un avion a un creneau\n");
    printf("10. Verifier la maintenance (Option 1)\n");
    printf("11. Fin de maintenance (Option 1)\n");
    printf("12. Ajouter des heures de vol (Option 1)\n");
    printf("13. Ajouter une intervention (Option 2)\n");
    printf("14. Historique d'un avion (Option 2)\n");
    printf("15. Supprimer une intervention (Option 2)\n");
    printf(" 0. Quitter\n");
    printf("Votre choix : ");
}

int main()
{
    int choix, r, n;                            
    int critere, capMin, dispo, passagers, heures;
    char id[10], texte[30], etat[20], type[30]; 
    Avion a, liste[MAX_AVIONS];                 
    Creneau c;
    Intervention it, hist[MAX_INTERVENTIONS];
    Date d, d2;

    do                                          
    {
        afficherMenu();
        scanf("%d", &choix);                    
        printf("\n");

        switch (choix)                          
        {
        case 1:                                 
            a = saisirAvion();
            r = ajouterAvion(FICHIER_AVIONS, a);
            if (r == 1)
                printf("Avion ajoute.\n");
            else if (r == 0)
                printf("Erreur : id ou immatriculation deja utilise.\n");
            else if (r == -1)
                printf("Erreur : saisie invalide.\n");
            else
                printf("Erreur : fichier plein.\n");
            break;                              

        case 2:                                 
            printf("Id de l'avion a modifier : ");
            scanf("%s", id);
            printf("Nouvelles valeurs (l'id ne change pas) :\n");
            a = saisirAvion();
            r = modifierAvion(FICHIER_AVIONS, id, a);
            if (r == 1)
                printf("Avion modifie.\n");
            else if (r == 0)
                printf("Erreur : avion introuvable.\n");
            else if (r == -1)
                printf("Erreur : saisie invalide.\n");
            else
                printf("Erreur : immatriculation deja utilisee par un autre avion.\n");
            break;

        case 3:                                 
            printf("Id de l'avion a supprimer : ");
            scanf("%s", id);
            if (supprimerAvion(FICHIER_AVIONS, id) == 1)
                printf("Avion supprime.\n");
            else
                printf("Erreur : avion introuvable.\n");
            break;

        case 4:                                 
            printf("Id de l'avion : ");
            scanf("%s", id);
            a = rechercherAvion(FICHIER_AVIONS, id);
            if (a.id[0] == '\0')                
                printf("Avion introuvable.\n");
            else
                afficherAvion(a);
            break;

        case 5:                                 
            printf("Critere (0=immatriculation, 1=modele, 2=constructeur, 3=etat) : ");
            scanf("%d", &critere);
            printf("Texte a chercher : ");
            scanf("%s", texte);
            n = rechercherParCritere(FICHIER_AVIONS, liste, critere, texte);
            printf("%d avion(s) trouve(s) :\n", n);
            afficherListe(liste, n);
            break;

        case 6:                                 
            printf("Etat (Tous / Operationnel / En_Maintenance / Hors_Service) : ");
            scanf("%s", etat);
            printf("Capacite minimale (0 = aucune) : ");
            scanf("%d", &capMin);
            printf("Seulement avec des places libres ? (1 = oui, 0 = non) : ");
            scanf("%d", &dispo);
            n = filtrerAvions(FICHIER_AVIONS, liste, etat, capMin, dispo);
            printf("%d avion(s) trouve(s) :\n", n);
            afficherListe(liste, n);
            break;

        case 7:                                
            n = chargerAvions(FICHIER_AVIONS, liste, MAX_AVIONS);
            printf("%d avion(s) :\n", n);
            afficherListe(liste, n);
            break;

        case 8:                                 
            c = saisirCreneau();
            printf("Nombre de passagers prevus : ");
            scanf("%d", &passagers);
            n = rechercherAvionsDisponibles(FICHIER_AVIONS, FICHIER_CRENEAUX, c, passagers, liste);
            printf("%d avion(s) disponible(s) :\n", n);
            afficherListe(liste, n);
            break;

        case 9:                                 
            printf("Id de l'avion a affecter : ");
            scanf("%s", id);
            c = saisirCreneau();
            printf("Nombre de passagers prevus : ");
            scanf("%d", &passagers);
            r = selectionnerAvion(FICHIER_AVIONS, FICHIER_CRENEAUX, id, c, passagers);
            if (r == 1)
                printf("Avion affecte au creneau.\n");
            else if (r == 0)
                printf("Erreur : avion introuvable.\n");
            else if (r == -1)
                printf("Erreur : l'avion n'est pas operationnel.\n");
            else if (r == -2)
                printf("Erreur : capacite insuffisante.\n");
            else
                printf("Erreur : l'avion est deja pris sur ce creneau.\n");
            break;

        case 10:                                
            printf("Id de l'avion : ");
            scanf("%s", id);
            d = saisirDate("Date d'aujourd'hui");
            r = verifierMaintenance(FICHIER_AVIONS, id, d);
            if (r == 1)
                printf("ECHEANCE ATTEINTE : l'avion passe En_Maintenance et ne peut plus etre affecte.\n");
            else if (r == 0)
                printf("Rien a signaler.\n");
            else
                printf("Erreur : avion introuvable.\n");
            break;

        case 11:                                
            printf("Id de l'avion : ");
            scanf("%s", id);
            d = saisirDate("Nouvelle date de revision");
            d2 = saisirDate("Nouvelle echeance");
            r = finMaintenance(FICHIER_AVIONS, id, d, d2);
            if (r == 1)
                printf("Maintenance terminee : l'avion est Operationnel.\n");
            else if (r == 0)
                printf("Erreur : avion introuvable.\n");
            else
                printf("Erreur : dates invalides.\n");
            break;

        case 12:                                
            printf("Id de l'avion : ");
            scanf("%s", id);
            printf("Heures a ajouter : ");
            scanf("%d", &heures);
            r = ajouterHeuresVol(FICHIER_AVIONS, id, heures);
            if (r == -1)
                printf("Erreur : avion introuvable ou heures negatives.\n");
            else
                printf("Nouveau total : %d h.\n", r);
            break;

        case 13:                                
            printf("Id de l'avion : ");
            scanf("%s", it.idAvion);
            it.date = saisirDate("Date de l'intervention");
            printf("Type (sans espace, ex : Revision_A) : ");
            scanf("%s", it.type);
            printf("Duree (heures) : ");
            scanf("%d", &it.duree);
            printf("Cout (DT) : ");
            scanf("%f", &it.cout);              
            if (ajouterIntervention(FICHIER_HISTORIQUE, it) == 1)
                printf("Intervention enregistree.\n");
            else
                printf("Erreur : saisie invalide.\n");
            break;

        case 14:                               
            printf("Id de l'avion : ");
            scanf("%s", id);
            n = historiqueAvion(FICHIER_HISTORIQUE, id, hist);
            printf("%d intervention(s) :\n", n);
            for (r = 0; r < n; r++)             
                printf("%02d/%02d/%d | %s | %d h | %.2f DT\n",
                       hist[r].date.jour, hist[r].date.mois, hist[r].date.annee,
                       hist[r].type, hist[r].duree, hist[r].cout);
            printf("TOTAL : %d h, %.2f DT\n", totalDuree(hist, n), totalCout(hist, n));
            break;

        case 15:                                
            printf("Id de l'avion : ");
            scanf("%s", id);
            d = saisirDate("Date de l'intervention");
            printf("Type : ");
            scanf("%s", type);
            if (supprimerIntervention(FICHIER_HISTORIQUE, id, d, type) == 1)
                printf("Intervention supprimee.\n");
            else
                printf("Erreur : intervention introuvable.\n");
            break;

        case 0:                                 
            printf("Au revoir !\n");
            break;

        default:                                
            printf("Choix invalide.\n");
        }
    } while (choix != 0);                       

    return 0;                                   
}
