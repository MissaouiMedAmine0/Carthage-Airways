#include <stdio.h>
#include <string.h>
#include "auth.h"

int authentifier(char *filename, const char *login, const char *mdp, char *role)
{
    char l[30], m[30], r[20];
    FILE *f = fopen(filename, "r");
    if (f == NULL)
        return 0;
    while (fscanf(f, "%29s %29s %19s", l, m, r) == 3)
        if (strcmp(l, login) == 0 && strcmp(m, mdp) == 0)
        {
            strcpy(role, r);
            fclose(f);
            return 1;
        }
    fclose(f);
    return 0;
}
