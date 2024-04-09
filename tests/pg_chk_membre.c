#include "../src/server.h"

#define PRINT_BOOL(Value) Value >= 0 ? (Value ? "Success" : "Echec") : "Fail"

int main()
{

  db_pg_initialize();

  int m1 = db_pg_new_membre("Member1", "Prenom", "grade", "m1@api.loc", "mdps");
  if(m1 < 1)
  {
    exit(0);
  }
  
  printf("Member: %d\n", m1);
  printf("Check using Nom, Prenom : %s\n",PRINT_BOOL(db_pg_chck_membre(-1, "Member1", "Prenom", NULL, NULL, NULL)));
  printf("Check Using Email: %s\n", PRINT_BOOL(db_pg_chck_membre(-1, NULL, NULL, NULL, "m1@api.loc", NULL)));
  printf("Check Using Email & Password: %s\n", PRINT_BOOL(db_pg_chck_membre(-1, NULL, NULL, NULL, "m1@api.loc", "mdps")));
  printf("Check Using ID: %s\n", PRINT_BOOL(db_pg_chck_membre(m1, NULL, NULL, NULL, NULL, NULL)));
}
