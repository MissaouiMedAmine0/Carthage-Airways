#ifndef GESTIONAVION_H      
#define GESTIONAVION_H      

#define MAX_AVIONS 200          
#define MAX_INTERVENTIONS 500   
#define MAX_CRENEAUX 500        




typedef struct
{
    int jour;               
    int mois;               
    int annee;              
} Date;


typedef struct
{
    char id[10];                
    char immatriculation[15];   
    char modele[30];            
    char constructeur[20];      
    int capaciteMax;                                               
    int placesReservees;        
    int anneeService;                                              
    char etat[20];              
    Date derniereRevision;      
    Date prochaineEcheance;      
    int heuresVol;               
} Avion;


typedef struct
{
    char idAvion[10];          
    Date date;                 
    char type[30];             
    int duree;                  
    float cout;              
} Intervention;


typedef struct
{
    char idAvion[10];           
    Date date;                  
    int heureDep;               
    int minDep;                 
    int heureArr;               
    int minArr;                 
} Creneau;

int dateValide(Date d);                      
int comparerDates(Date d1, Date d2);         
int etatValide(char *etat);                
int controleSaisie(Avion a);                 
int calculerPlacesDispo(Avion a);            


int chargerAvions(char *fichier, Avion tab[], int max);      
int sauvegarderAvions(char *fichier, Avion tab[], int n);    

int ajouterAvion(char *fichier, Avion a);                    
int modifierAvion(char *fichier, char *id, Avion nouveau);   
int supprimerAvion(char *fichier, char *id);                 
Avion rechercherAvion(char *fichier, char *id);          

int rechercherParCritere(char *fichier, Avion res[], int critere, char *valeur);
                          
int filtrerAvions(char *fichier, Avion res[], char *etat, int capaciteMin, int seulementDispo);
                         


int enMinutes(int heure, int minute);                        
int chevauche(Creneau c1, Creneau c2);                     
int estDisponible(char *fichierCreneaux, char *idAvion, Creneau c); 
int rechercherAvionsDisponibles(char *fichierAvions, char *fichierCreneaux, Creneau c, int passagers, Avion res[]);
                          
int selectionnerAvion(char *fichierAvions, char *fichierCreneaux, char *id, Creneau c, int passagers);
                          

int peutEtreAffecte(Avion a);                              
int verifierMaintenance(char *fichier, char *id, Date aujourdhui);   
int finMaintenance(char *fichier, char *id, Date revision, Date echeance);
int ajouterHeuresVol(char *fichier, char *id, int heures);  


int chargerInterventions(char *fichier, Intervention tab[], int max);
int sauvegarderInterventions(char *fichier, Intervention tab[], int n);
int ajouterIntervention(char *fichier, Intervention it);                   
int supprimerIntervention(char *fichier, char *idAvion, Date d, char *type);  
int historiqueAvion(char *fichier, char *idAvion, Intervention res[]);        
float totalCout(Intervention tab[], int n);                  
int totalDuree(Intervention tab[], int n);           

#endif                    
