#include "structs.h"
#include <stdlib.h>

void free_admin(ADMIN *A)
{
  if(A != NULL)
  {
    if(A->email != NULL)
      free(A -> email);
    if(A->PASS != NULL)
      free(A->PASS);
    free(A);
  }
}

void free_membre(PERSONNE *M)
{
  if(M != NULL)
  {
    if(M->NOM != NULL)
      free(M->NOM);
    if(M->PRENOM != NULL)
      free(M->PRENOM);
    if(M->EMAIL != NULL)
      free(M->EMAIL);
    if(M->GRADE != NULL)
      free(M->GRADE);
    if(M->MDPS != NULL)
      free(M->MDPS);
    free(M);
  }
}

void free_production(PRODUCTION *P)
{
  if(P != NULL)
  {
    if(P->IDENTIFIANT != NULL)
      free(P->IDENTIFIANT);
    if(P->TYPEPROD != NULL)
      free(P->TYPEPROD);
    free(P);
  }
}
