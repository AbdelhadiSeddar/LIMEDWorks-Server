#include "../src/server.h"
#include <stdlib.h>
#include <inttypes.h>


int main() {

  db_pg_initialize();

  int res = db_pg_new_equipe(
    1, 
    "test Equipe 1 de groupe",
    "TE1G",
    "Systeme Informatique");

  printf("Result: %d\n", res);
  return EXIT_SUCCESS;
}
