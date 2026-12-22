#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <ctype.h>
#include <time.h>
#include "passager.h"

char passager_connecte[20] = "";

/* ---------- Utilitaires internes ---------- */
static void cpy(char *d, const char *s, size_t n) { snprintf(d, n, "%s", s); }

static int split(char *line, char *f[], int n)
{
    int k = 0;
    char *p = line;
    f[k++] = p;
    while (*p && k < n) {
        if (*p == ';') { *p = '\0'; f[k++] = p + 1; }
        p++;
    }
    return k;
}

static int parse(char *line, Passager *p)
{
    char *f[16];
    line[strcspn(line, "\r\n")] = '\0';
    if (split(line, f, 16) != 16) return 0;
    cpy(p->id, f[0], 20);  cpy(p->nom, f[1], 30);  cpy(p->prenom, f[2], 30);
    p->jour = atoi(f[3]);  p->mois = atoi(f[4]);   p->annee = atoi(f[5]);
    cpy(p->sexe, f[6], 10); cpy(p->nationalite, f[7], 30);
    cpy(p->email, f[8], 50); cpy(p->tel, f[9], 20); cpy(p->adresse, f[10], 100);
    p->pmr = atoi(f[11]);  p->newsletter = atoi(f[12]);
    p->points = atoi(f[13]); p->bloque = atoi(f[14]);
    cpy(p->motif, f[15], 100);
    return 1;
}

static void ecrire(FILE *f, Passager *p)
{
    fprintf(f, "%s;%s;%s;%d;%d;%d;%s;%s;%s;%s;%s;%d;%d;%d;%d;%s\n",
        p->id, p->nom, p->prenom, p->jour, p->mois, p->annee, p->sexe,
        p->nationalite, p->email, p->tel, p->adresse,
        p->pmr, p->newsletter, p->points, p->bloque, p->motif);
}

static int index_de(Passager *t, int n, const char *id)
{
    int i;
    for (i = 0; i < n; i++)
        if (strcmp(t[i].id, id) == 0) return i;
    return -1;
}

static void minuscules(char *d, const char *s)
{
    while (*s) *d++ = tolower((unsigned char)*s++);
    *d = '\0';
}

/* ---------- Fichier ---------- */
int charger_tous(Passager *t, int max)
{
    FILE *f = fopen(F_PASSAGERS, "r");
    char ligne[600];
    int n = 0;
    if (!f) return 0;
    while (n < max && fgets(ligne, sizeof ligne, f))
        if (parse(ligne, &t[n])) n++;
    fclose(f);
    return n;
}

int sauver_tous(Passager *t, int n)
{
    FILE *f = fopen(F_PASSAGERS, "w");
    int i;
    if (!f) return 0;
    for (i = 0; i < n; i++) ecrire(f, &t[i]);
    fclose(f);
    return 1;
}

/* ---------- CRUD ---------- */
int ajouter_passager(Passager p)
{
    Passager *t = malloc(MAX_PASSAGERS * sizeof(Passager));
    int n = charger_tous(t, MAX_PASSAGERS), i, res = 1;

    if (index_de(t, n, p.id) >= 0) res = 0;
    for (i = 0; i < n && res == 1; i++)
        if (strcasecmp(t[i].email, p.email) == 0) res = -1;
    if (res == 1 && n < MAX_PASSAGERS) {
        p.points = 0; p.bloque = 0; p.motif[0] = '\0';
        t[n++] = p;
        sauver_tous(t, n);
    }
    free(t);
    return res;
}

int modifier_passager(char *id, Passager nv)
{
    Passager *t = malloc(MAX_PASSAGERS * sizeof(Passager));
    int n = charger_tous(t, MAX_PASSAGERS), i = index_de(t, n, id), j, res = 1;

    if (i < 0) res = 0;
    else {
        for (j = 0; j < n; j++)
            if (j != i && strcasecmp(t[j].email, nv.email) == 0) res = -1;
        if (res == 1) {
            nv.points = t[i].points;
            nv.bloque = t[i].bloque;
            cpy(nv.motif, t[i].motif, 100);
            t[i] = nv;
            sauver_tous(t, n);
        }
    }
    free(t);
    return res;
}

int supprimer_passager(char *id)
{
    Passager *t = malloc(MAX_PASSAGERS * sizeof(Passager));
    int n = charger_tous(t, MAX_PASSAGERS), i = index_de(t, n, id);
    if (i >= 0) {
        for (; i < n - 1; i++) t[i] = t[i + 1];
        sauver_tous(t, n - 1);
        free(t);
        return 1;
    }
    free(t);
    return 0;
}

int chercher_passager(char *id, Passager *p)
{
    Passager *t = malloc(MAX_PASSAGERS * sizeof(Passager));
    int n = charger_tous(t, MAX_PASSAGERS), i = index_de(t, n, id);
    if (i >= 0) *p = t[i];
    free(t);
    return i >= 0;
}

/* ---------- Recherche / filtre / tri ---------- */
int filtrer(Passager *t, int n, const char *crit, int bloques_seuls, Passager *r)
{
    char c[60], a[60], b[60];
    int i, m = 0;
    minuscules(c, crit);
    for (i = 0; i < n; i++) {
        if (bloques_seuls && !t[i].bloque) continue;
        minuscules(a, t[i].id);
        minuscules(b, t[i].nom);
        if (c[0] == '\0' || strstr(a, c) || strstr(b, c))
            r[m++] = t[i];
    }
    return m;
}

static int cmp_asc(const void *a, const void *b)
{ return strcasecmp(((Passager *)a)->nom, ((Passager *)b)->nom); }
static int cmp_desc(const void *a, const void *b)
{ return -cmp_asc(a, b); }

void trier_par_nom(Passager *t, int n, int croissant)
{ qsort(t, n, sizeof(Passager), croissant ? cmp_asc : cmp_desc); }

/* ---------- Contrôles ---------- */
int date_valide(int j, int m, int a)
{
    int jm[] = {31,28,31,30,31,30,31,31,30,31,30,31};
    time_t now = time(NULL);
    struct tm *lt = localtime(&now);
    if (a < 1900 || a > lt->tm_year + 1900 || m < 1 || m > 12 || j < 1) return 0;
    if (m == 2 && ((a % 4 == 0 && a % 100 != 0) || a % 400 == 0)) jm[1] = 29;
    return j <= jm[m - 1];
}

int age_passager(Passager p)
{
    time_t now = time(NULL);
    struct tm *lt = localtime(&now);
    int age = lt->tm_year + 1900 - p.annee;
    if (lt->tm_mon + 1 < p.mois || (lt->tm_mon + 1 == p.mois && lt->tm_mday < p.jour))
        age--;
    return age;
}

/* ---------- Fidélité ---------- */
const char *niveau_fidelite(int pts)
{
    if (pts >= 600) return "Platinum";
    if (pts >= 300) return "Gold";
    if (pts >= 100) return "Silver";
    return "Standard";
}

int remise(int pts)
{
    if (pts >= 600) return 15;
    if (pts >= 300) return 10;
    if (pts >= 100) return 5;
    return 0;
}

void ajouter_points(char *id, float montant_dt)
{
    Passager *t = malloc(MAX_PASSAGERS * sizeof(Passager));
    int n = charger_tous(t, MAX_PASSAGERS), i = index_de(t, n, id);
    if (i >= 0) {
        t[i].points += (int)(montant_dt / 10);
        sauver_tous(t, n);
    }
    free(t);
}

/* ---------- Blocage ---------- */
static int set_blocage(char *id, int etat, char *motif)
{
    Passager *t = malloc(MAX_PASSAGERS * sizeof(Passager));
    int n = charger_tous(t, MAX_PASSAGERS), i = index_de(t, n, id);
    if (i >= 0) {
        t[i].bloque = etat;
        cpy(t[i].motif, etat ? motif : "", 100);
        sauver_tous(t, n);
    }
    free(t);
    return i >= 0;
}
int bloquer(char *id, char *motif) { return set_blocage(id, 1, motif); }
int reactiver(char *id)            { return set_blocage(id, 0, ""); }

int est_bloque(char *id, char *motif_out)
{
    Passager p;
    if (!chercher_passager(id, &p)) return 0;
    if (motif_out) cpy(motif_out, p.motif, 100);
    return p.bloque;
}

/* ---------- Statistiques ---------- */
void stats_passagers(int age[5], int niv[4])
{
    Passager *t = malloc(MAX_PASSAGERS * sizeof(Passager));
    int n = charger_tous(t, MAX_PASSAGERS), i, a;
    memset(age, 0, 5 * sizeof(int));
    memset(niv, 0, 4 * sizeof(int));
    for (i = 0; i < n; i++) {
        a = age_passager(t[i]);
        age[a < 18 ? 0 : a < 30 ? 1 : a < 45 ? 2 : a < 60 ? 3 : 4]++;
        niv[t[i].points >= 600 ? 3 : t[i].points >= 300 ? 2 :
            t[i].points >= 100 ? 1 : 0]++;
    }
    free(t);
}

/* ADAPTEZ PASSAGER_COL au fichier reservations de votre collegue (0 = 1re colonne) */
#define PASSAGER_COL 1
int nb_reservations(char *id)
{
    FILE *f = fopen(F_RESERV, "r");
    char ligne[600], *f_[20];
    int nb = 0;
    if (!f) return 0;
    while (fgets(ligne, sizeof ligne, f)) {
        ligne[strcspn(ligne, "\r\n")] = '\0';
        if (split(ligne, f_, 20) > PASSAGER_COL && strcmp(f_[PASSAGER_COL], id) == 0)
            nb++;
    }
    fclose(f);
    return nb;
}
