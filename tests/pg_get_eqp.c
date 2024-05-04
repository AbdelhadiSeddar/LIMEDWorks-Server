#include "../src/server.h"
#include <stdlib.h>

void print(EQUIPE *Equipe)
{
  printf("Equipe: %d\n", Equipe->ID);
  printf("\t-Intitule : %s\n", Equipe->INTITULE);
  printf("\t-ID Chef: %d\n", Equipe->IDCHEF);
  printf("\t-Acronym: %s\n", Equipe->ACRONYM);
  printf("\t-Domaine: %s\n", Equipe->DOMAINE);
}

void prints(EQUIPE**Equipes, int nMembres)
{
  for (int i = 0; i < nMembres; i++) {
      print(Equipes[i]);
  }
}
int main()
{
  db_pg_initialize();

  EQUIPE **Equipes;
  int nEquipes;

  int  res = db_pg_get_equipes
    (
      &nEquipes, 
      &Equipes, 
      NULL,
      -1, 
      NULL,
      -1,
      NULL,
      NULL
    );

  printf("Fetch Result1: %d\n", res);
  if(res == 1)
  {
    prints(Equipes, nEquipes);
  }
  int i[]= { 99 };
  res = db_pg_get_equipes
    (
      &nEquipes, 
      &Equipes, 
      (i),
      1,
      NULL,
      -1,
      NULL,
      NULL
    );

  printf("Fetch Result2: %d\n", res);
  if(res == 1)
  {
    prints(Equipes, nEquipes);
  }

 return EXIT_SUCCESS;
}
