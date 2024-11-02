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

void free_admins(ADMIN **t, int n)
{
  if(!n)
    return;
  for(int i = 0; i < n ; i++)
  {
    if(t[i])  free_admin(t[i]);
  }
  free(t);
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

void free_membres(PERSONNE **t, int n)
{
  if(!n)
    return;
  for(int i = 0; i < n ; i++)
  {
    if(t[i])  free_membre(t[i]);
  }
  free(t);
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

void free_equipes(EQUIPE **t, int n)
{
  if(!n)
    return;
  for(int i = 0; i < n ; i++)
  {
    if(t[i])  free_equipe(t[i]);
  }
  free(t);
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

void free_productions(PRODUCTION **t, int n)
{
  if(!n || !t)
    return;
  for(int i = 0; i < n ; i++){
    if(t[i]) free_production(t[i]);
  }
  free(t);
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

void free_chapitres(CHAPITRE **t, int n)
{
  if(!n)
    return;
  for(int i = 0; i < n ; i++)
  {
    if(t[i]) free_chapitre(t[i]);
  }
  free(t);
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

void free_communications(COMMUNICATION **t, int n)
{
  if(!n)
    return;
  for(int i = 0; i < n ; i++)
  {
    if(t[i])  free_communication(t[i]);
  }
  free(t);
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

void free_publications(PUBLICATION **t, int n)
{
  if(!n)
    return;
  for(int i = 0; i < n ; i++)
  {
    if(t[i])  free_publication(t[i]);
  }
  free(t);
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

void free_ouvrages(OUVRAGE **t, int n)
{
  if(!n)
    return;
  for(int i = 0; i < n ; i++)
  {
    if(t[i])  free_ouvrage(t[i]);
  }
  free(t);
}

void free_publie(PUBLIE *P)
{
  if(P != NULL)
  {
    free(P);
  }
}

void free_publies(PUBLIE **t, int n)
{
  if(!n)
    return;
  for(int i = 0; i < n ; i++)
  {
    if(t[i]){
      free_publie(t[i]);
      t[i] = NULL;
    }
  }
  free(t);
}
