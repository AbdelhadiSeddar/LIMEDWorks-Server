#include "../src/server.h"
#include <stdlib.h>
#include <inttypes.h>


int main() {

  db_pg_initialize();

  int res = db_pg_new_equipe(
    99, 
    "test Equipe 1 de groupe",
    "TE1G",
    "Systeme Informatique");

  printf("Addition Result: %d\n", res);

  printf("Check Using NumEqp: %d\n", db_pg_chck_equipe( 99, NULL, -1, NULL, NULL));
  printf("Check Using Intitule: %d\n", db_pg_chck_equipe( -1, "test Equipe 1 de groupe", -1, NULL, NULL));
  printf("Check Using Acronym: %d\n", db_pg_chck_equipe(-1, NULL, -1, "TE1G", NULL));
  printf("Check Using Domaine: %d\n", db_pg_chck_equipe(-1, NULL, -1, NULL, "Systeme Informatique"));
  return EXIT_SUCCESS;
}
