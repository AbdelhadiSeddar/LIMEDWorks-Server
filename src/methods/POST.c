#include "POST.h"
#include "../Handler.h"
#include "../db/postgres.h"
#include "../lib/cJSON.h"
#include "../vars.h"
#include <stdio.h>

cJSON *POST_membre(int* status, REQUEST* Rqst)
{
  cJSON *root = handler_generateValidationJSON();
  cJSON *arg;
  char *expected;

  CheckStringExistance("nomM")
  char *nomM = cJSON_GetStringValue(arg);
  
  CheckStringExistance("prenomM")
  char *prenomM = cJSON_GetStringValue(arg);

  CheckStringExistance("grade")
  char *grade = cJSON_GetStringValue(arg);

  CheckStringExistance("emailM")
  char *emailM = cJSON_GetStringValue(arg);
  
  if(db_pg_chck_membre(-1, NULL, NULL, NULL, emailM, NULL))
    return handler_gen_ERR_EXISTS_ARGUMENTS(root, status, "emailM");

  CheckStringExistance("mdpsM")
  char *mdpsM = cJSON_GetStringValue(arg);

  if(!__DB_PG_INIT)
    return handler_gen_ERR_DB_UNINITIALIZED(root, status);

  int re = db_pg_new_membre(nomM, prenomM, grade, emailM, mdpsM);
  CheckDBReturn(re)
  return root;
}

cJSON *POST_equipe(int* status, REQUEST* Rqst)
{
  cJSON *root = handler_generateValidationJSON();
  cJSON *arg;
  char *expected;

  CheckNumberExistance("numEqp")
  int numEqp =(int)cJSON_GetNumberValue(arg);
  if(db_pg_chck_equipe(numEqp, NULL, -1, NULL, NULL))
    return handler_gen_ERR_EXISTS_ARGUMENTS(root, status, "numEqp");
  
  
  CheckStringExistance("intituleEqp")
  char *intituleEqp = cJSON_GetStringValue(arg); 
  
  CheckStringExistance("acronyme")
  char *acronym = cJSON_GetStringValue(arg);
  
  CheckStringExistance("domaine")
  char *domaine = cJSON_GetStringValue(arg);

  if(!__DB_PG_INIT)
    return handler_gen_ERR_DB_UNINITIALIZED(root, status);

  int re = db_pg_new_equipe(numEqp, intituleEqp, acronym, domaine);
  CheckDBReturn(re)
  return root;
}

cJSON *POST_publie(int* status, REQUEST* Rqst)
{
  cJSON *root = handler_generateValidationJSON();
  cJSON *arg;
  char *expected;

  char *intitule, *edition, *lieu, *volume, *interval1, *interval2, *numPage, *identifiant = NULL;
  char *titre1, *titre2, *type;
  int64_t Date1, Date2;
  int npages;
  CheckArrayExistance("idMs")
  int nArray = cJSON_GetArraySize(arg);
  int idMs[nArray];
  int u = 0;
  cJSON *i;
  cJSON_ArrayForEach(i, arg)
  {
    if(!cJSON_IsNumber(i))
      return handler_gen_ERR_INVALID_ARG(root, status, "idMs Element", "Must be an Integer Array");
    idMs[u] = (int)cJSON_GetNumberValue(i);
    if(!db_pg_chck_membre(idMs[u], NULL, NULL, NULL, NULL, NULL))
      return handler_gen_ERR_NOEXISTS_ARGUMENTS(root, status, "idMs");
    u++;
  }
  
  CheckStringExistance("typeProd")
  char* Type = cJSON_GetStringValue(arg);
  if(!strcmp(Type, "chapitre"))
  {
    CheckStringExistance("intituleChap")
    intitule = cJSON_GetStringValue(arg);
    CheckStringExistance("editionChap")
    edition = cJSON_GetStringValue(arg);
    CheckStringExistance("lieuPublicationChap")
    lieu = cJSON_GetStringValue(arg);
    CheckStringExistance("volumeChap")
    volume = cJSON_GetStringValue(arg);
    CheckStringExistance("datePublicationChap")
    Date1 = parse_time(cJSON_GetStringValue(arg));
    CheckStringExistance("intervalPagesChap")
    interval1 = cJSON_GetStringValue(arg);
    if(CheckExistance("identifiant"))
    {
      CheckStringExistance("identifiant")
      identifiant = cJSON_GetStringValue(arg);
    }
  }
  else if(!strcmp(Type, "communication"))
  {
    CheckStringExistance("titreCom")
    titre1 = cJSON_GetStringValue(arg);
    CheckStringExistance("titreManifestation")
    titre2 = cJSON_GetStringValue(arg);
    CheckStringExistance("dateComDeb")
    Date1 = parse_time(cJSON_GetStringValue(arg));
    CheckStringExistance("dateComFin")
    Date2 = parse_time(cJSON_GetStringValue(arg));
    CheckStringExistance("lieu")
    lieu = cJSON_GetStringValue(arg);
    CheckStringExistance("typeCom")
    type = cJSON_GetStringValue(arg);
    if(!strcmp(type, "international") && CheckExistance("identifiant"))
    {
      CheckStringExistance("identifiant")
      identifiant = cJSON_GetStringValue(arg);
    }
  }
  else if(!strcmp(Type, "publication"))
  {
    CheckStringExistance("titrePub")
    titre1 = cJSON_GetStringValue(arg);
    CheckStringExistance("titreJournal")
    titre2 = cJSON_GetStringValue(arg);
    CheckStringExistance("volumePub")
    volume = cJSON_GetStringValue(arg);
    CheckStringExistance("intervalPagesPub")
    interval1 = cJSON_GetStringValue(arg);
    CheckStringExistance("numPage")
    numPage = cJSON_GetStringValue(arg);
    CheckStringExistance("datePub")
    Date1 = parse_time(cJSON_GetStringValue(arg));
    CheckStringExistance("typePub")
    type = cJSON_GetStringValue(arg);
    CheckStringExistance("identifiant")
    identifiant = cJSON_GetStringValue(arg);
  }
  else if(!strcmp(Type, "ouvrage"))
  {
    CheckStringExistance("intituleOuv")
    intitule = cJSON_GetStringValue(arg);
    CheckStringExistance("editionOuv")
    edition = cJSON_GetStringValue(arg);  
    CheckStringExistance("lieuOuv") 
    lieu = cJSON_GetStringValue(arg);
    CheckStringExistance("volumeOuv")
    volume = cJSON_GetStringValue(arg);
    CheckStringExistance("datePublicationOuv")
    Date1 = strtoll(cJSON_GetStringValue(arg), NULL, 10);
    CheckNumberExistance("nbrPages")
    npages = cJSON_GetNumberValue(arg);
    if(CheckExistance("identifiant"))
    {
      CheckStringExistance("identifiant")
      identifiant = cJSON_GetStringValue(arg);
    }
  }
  else
  {
    return handler_gen_ERR_INVALID_ARG
    (
      root,
      status,
      "typeProd",
      "Type Production Must be either {chapitre, communication, publication, ouvrage}"
    );
  }
  if(!__DB_PG_INIT)
    return handler_gen_ERR_DB_UNINITIALIZED(root, status);


  int64_t re64 = db_pg_new_production(identifiant == NULL ? "" : identifiant, Type);
  CheckDBReturn(re64)

  int re;
  if(!strcmp(Type, "chapitre"))
    re = db_pg_new_chapitre(re64, intitule, edition, lieu, volume, Date1, interval1);
  else if(!strcmp(Type, "communication"))
    re = db_pg_new_communication(re64, titre1, titre2, Date1, Date2, lieu, type);
  else if(!strcmp(Type, "publication"))
    re = db_pg_new_publication(re64, titre1, titre2, volume, numPage, interval1, Date1, Type);
  else if(!strcmp(Type, "ouvrage"))
    re = db_pg_new_ouvrage(re64, intitule, edition, lieu, volume, Date1, npages);
  CheckDBReturn(re)

  re = db_pg_new_publie_membres(nArray, idMs, re64);
  CheckDBReturn(re)
  
  return root;
}
