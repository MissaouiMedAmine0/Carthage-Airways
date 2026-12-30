#ifndef AUTH_H
#define AUTH_H
/* renvoie 1 et remplit role si le couple est correct, 0 sinon */
int authentifier(char *filename, const char *login, const char *mdp, char *role);
#endif
