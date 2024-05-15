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

void free_equipe(EQUIPE *E)
{
  if(E != NULL)
  {
    if(E->INTITULE != NULL)
      free(E->INTITULE);
    if(E->ACRONYM != NULL)
      free(E->ACRONYM);
    if(E->DOMAINE != NULL)
      free(E->DOMAINE);
    free(E);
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

void free_chapitre(CHAPITRE *C)
{
  if(C != NULL)
  {
    if(C->INTITULE != NULL)
      free(C->INTITULE);
    if(C->EDITION != NULL)
      free(C->EDITION);
    if(C->LIEU != NULL)
      free(C->LIEU);
    if(C->VOLUME != NULL)
      free(C->VOLUME);
    if(C->INTERVAL != NULL)
      free(C->INTERVAL);
    if(C->IDENTIFIANT != NULL)
      free(C->IDENTIFIANT);
    if(C->TYPEPROD != NULL)
      free(C->TYPEPROD);
    free(C);
  }
}

void free_communication(COMMUNICATION *C)
{
  if(C != NULL)
  {
    if(C->TITRECOM != NULL)
      free(C->TITRECOM);
    if(C->TITREMAN != NULL)
      free(C->TITREMAN);
    if(C->LIEU != NULL)
      free(C->LIEU);
    if(C->TYPE != NULL)
      free(C->TYPE);
    if(C->IDENTIFIANT != NULL)
      free(C->IDENTIFIANT);
    if(C->TYPEPROD != NULL)
      free(C->TYPEPROD);
    free(C);
  }
}

void free_publication(PUBLICATION *C)
{
  if(C != NULL)
  {
    if(C->TITREPUB != NULL)
      free(C->TITREPUB);
    if(C->TITREJRNL != NULL)
      free(C->TITREJRNL);
    if(C->NUMPAGE != NULL)
      free(C->NUMPAGE);
    if(C->VOLUME != NULL)
      free(C->VOLUME);
    if(C->INTERVALPAGES != NULL)
      free(C->INTERVALPAGES);
    if(C->TYPE != NULL)
      free(C->TYPE);
    if(C->IDENTIFIANT != NULL)
      free(C->IDENTIFIANT);
    if(C->TYPEPROD != NULL)
      free(C->TYPEPROD);
    free(C);
  }
}

void free_ouvrage(OUVRAGE *C)
{
  if(C != NULL)
  {
    if(C->INTITULE != NULL)
      free(C->INTITULE);
    if(C->EDITION != NULL)
      free(C->EDITION);
    if(C->LIEU != NULL)
      free(C->LIEU);
    if(C->VOLUME != NULL)
      free(C->VOLUME);
    if(C->IDENTIFIANT != NULL)
      free(C->IDENTIFIANT);
    if(C->TYPEPROD != NULL)
      free(C->TYPEPROD);
    free(C);
  }
}

void free_publie(PUBLIE *P)
{
  if(P != NULL)
  {
    free(P);
  }
}

void free_membres(PERSONNE **l, int n)
{
  if(l != NULL)
    for (int i = 0; i < n; i++) {
      free_membre(l[i]);
    }
}

void free_productions(PRODUCTION **l, int n)
{
  if(l != NULL)
    for (int i = 0; i < n; i++) {
      free_production(l[i]);
    }
}
void free_chapitres(CHAPITRE **l, int n)
{
  if(l != NULL)
    for (int i = 0; i < n; i++) {
      free_chapitre(l[i]);
    }
}