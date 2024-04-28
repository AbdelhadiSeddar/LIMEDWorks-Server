#include "../src/db/postgres.h"

void afficher_info(int id)
{
  int n  = 0;
  EQUIPE **list = NULL;
  int eqp[] = { id };
  int re = db_pg_get_equipes(
    &n, 
    &list, 
    eqp, 
    1, 
    NULL, 
    -1, 
    NULL, 
    NULL
  );
  printf("Afficher %d\n", n);
  for(int i = 0 ; i < n ; i++)
  {
    printf("Equipe %d\n", list[i]->ID);
    printf("\t- ID Chef %d\n", list[i]->IDCHEF);
    printf("\t- Intitule %s\n", list[i]->INTITULE);
    printf("\t- Acronym %s\n", list[i]->ACRONYM);
    printf("\t- Domaine %s\n\n", list[i]->DOMAINE);
  }
}


int main()
{
  db_pg_initialize();
  int re = db_pg_new_equipe(
    4, 
    "Intitule", 
    "IT", 
    "Domaine");

  afficher_info(4);

  re = db_pg_updt_equipe(
    4,
    19,
    "TEST UPDATE", 
    2, 
    "TEST 2", 
    "TEST DOMAINE"
  );

  afficher_info(19);
}
