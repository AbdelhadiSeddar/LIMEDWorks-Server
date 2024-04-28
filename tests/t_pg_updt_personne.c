#include "../src/db/postgres.h"

void affivher_info(int id, const char *type)
{

  int n = 0;
  PERSONNE **list = NULL;

  int ids[] = { id }; 

  int re = db_pg_get_personne(
    &n, 
    &list, 
    ids, 
    1, 
    -2, 
    -2, 
    NULL, 
    NULL, 
    NULL, 
    NULL, 
    NULL, 
    type
  );

  for(int i = 0 ; i < n ; i ++)
  {
    printf("Personne %d\n", list[i]->ID);
    printf("\t- Nom %s \n", list[i]->NOM);
    printf("\t- Prenom %s \n", list[i]->PRENOM);
    printf("\t- Type %s \n", list[i]->TYPEPERS);
    if(!strcmp(list[i]->TYPEPERS, "membre"))
    {
      printf("\t- Num Equipe %d\n", list[i]->IDEq);
      //printf("\t- Valide %d\n", list[i]);
      printf("\t- Enail %s\n", list[i]->EMAIL);
      printf("\t- Grade %s\n", list[i]->GRADE);
      // I Would put MDPS but no
    }
  }
}

int main()
{
  db_pg_initialize();

  int re = db_pg_new_membre("Samir", "Test", "Master", "faulate", "mdps");

  affivher_info(re, "membre");

  int e1 = db_pg_updt_membre(
    re, 
    1, 
    19, 
    "Null", 
    "Null Prenom", 
    "Doctorat", 
    "Correct@email.com", 
    "mdps"
  );

  affivher_info(re, "membre");
}
