#include "../src/server.h"
#include <stdlib.h>


int main() {

  db_pg_initialize();

  int res = db_pg_new_membre(
    -1, 
    "Seddar", 
    "Abdelhadi", 
    "Membre", 
    "abdelhadi.seddar@bejaia.dz", 
    "mdps");

  printf("Result: %d\n", res);
  return EXIT_SUCCESS;
}
