#include <stdio.h>
#include <string.h>
#include "passager.h"



passager saisir_passager()
{
    passager p;

    printf("ID (CIN/passeport) : ");   scanf("%s", p.id);
    printf("Nom : ");                  scanf("%s", p.nom);
    printf("Prenom : ");               scanf("%s", p.prenom);
    printf("Date de naissance (j m a) : ");
    scanf("%d %d %d", &p.ddn.j, &p.ddn.m, &p.ddn.a);
    printf("Sexe (Homme/Femme) : ");   scanf("%s", p.sexe);
    printf("Nationalite : ");          scanf("%s", p.nationalite);
    printf("Email : ");                scanf("%s", p.email);
    printf("Telephone : ");            scanf("%s", p.telephone);
    printf("Adresse : ");              scanf("%s", p.adresse);

    p.assistance_pmr = 0;
    p.newsletter = 0;
    p.compte_bloque = 0;
    strcpy(p.motif_blocage, "aucun");
    p.points = 0;
    strcpy(p.niveau, "Standard");
    p.nb_reservations = 0;
    p.nb_vols = 0;
    return p;
}

int main()
{
    char fichier[] = "passager.txt";
    int choix = -1;
    char id[20], motif[100], email[50], tel[20], adr[100];
    float prix;
    int critere, top;
    passager p, r;

    while (choix != 0)
    {
        printf("\n===== GESTION DES PASSAGERS =====\n");
        printf("1. Ajouter\n");
        printf("2. Modifier\n");
        printf("3. Supprimer\n");
        printf("4. Chercher\n");
        printf("5. Trier croissant\n");
        printf("6. Trier decroissant\n");
        printf("7. Modifier coordonnees\n");
        printf("8. Bloquer un compte\n");
        printf("9. Reactiver un compte\n");
        printf("10. Verifier acces\n");
        printf("11. Ajouter points (billet)\n");
        printf("12. Ajouter une reservation\n");
        printf("13. Ajouter un vol\n");
        printf("14. Statistiques (age, fidelite, classement)\n");
        printf("0. Quitter\n");
        printf("Choix : ");
        scanf("%d", &choix);

        switch (choix)
        {
        case 1:
            p = saisir_passager();
            ajouter(fichier, p);
            break;
        case 2:
            printf("ID a modifier : "); scanf("%s", id);
            printf("--- Nouvelles informations ---\n");
            p = saisir_passager();
            modifier(fichier, id, p);
            break;
        case 3:
            printf("ID a supprimer : "); scanf("%s", id);
            supprimer(fichier, id);
            break;
        case 4:
            printf("ID a chercher : "); scanf("%s", id);
            r = chercher(fichier, id);
            if (strlen(r.id) == 0)
                printf("Passager introuvable\n");
            else
                printf("%s %s | %s | %s | niveau %s | %d points\n",
                       r.nom, r.prenom, r.email, r.telephone, r.niveau, r.points);
            break;
        case 5:
            trier_croissant(fichier);
            break;
        case 6:
            trier_decroissant(fichier);
            break;
        case 7:
            printf("ID : "); scanf("%s", id);
            printf("Nouvel email : ");     scanf("%s", email);
            printf("Nouveau telephone : "); scanf("%s", tel);
            printf("Nouvelle adresse : ");  scanf("%s", adr);
            modifier_coordonnees(fichier, id, email, tel, adr);
            break;
        case 8:
            printf("ID : "); scanf("%s", id);
            printf("Motif du blocage : "); scanf("%s", motif);
            bloquer_compte(fichier, id, motif);
            break;
        case 9:
            printf("ID : "); scanf("%s", id);
            reactiver_compte(fichier, id);
            break;
        case 10:
            printf("ID : "); scanf("%s", id);
            verifier_acces(fichier, id);
            break;
        case 11:
            printf("ID : "); scanf("%s", id);
            printf("Prix du billet (DT) : "); scanf("%f", &prix);
            ajouter_points_vol(fichier, id, prix);
            break;
        case 12:
            printf("ID : "); scanf("%s", id);
            ajouter_reservation(fichier, id);
            break;
        case 13:
            printf("ID : "); scanf("%s", id);
            ajouter_vol(fichier, id);
            break;
        case 14:
            printf("Classer par (3 = reservations, 4 = vols) : "); scanf("%d", &critere);
            printf("Top : "); scanf("%d", &top);
            statistiques_age(fichier, "stat_age.txt");
            statistiques_fidelite(fichier, "stat_fidelite.txt");
            classement_passagers(fichier, "classement.txt", critere, top);
            printf("Fichiers crees : stat_age.txt, stat_fidelite.txt, classement.txt\n");
            break;
        }
    }
    return 0;
}
