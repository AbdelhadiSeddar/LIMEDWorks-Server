#include "UPDATE.h"
#include "../auth.h"
#include "../db/postgres.h"
#include <stdint.h>
#include <stdio.h>
#include <string.h>

cJSON *UPDATE_equipe(int *status, REQUEST *Rqst)
{
  cJSON *root = handler_generateValidationJSON();
  cJSON *arg;
  char *expected;

  int numEqp = -2, nNumEqp = -1, ChefEqp = -1;
  char* intitule = NULL, *acronym = NULL, *domaine = NULL;

  if(Rqst ->BODY != NULL) {
    CheckNumberExistance("numEqp")
      numEqp = cJSON_GetNumberValue(arg);

    $$CheckNumberExistance("newnumEqp")
      nNumEqp = cJSON_GetNumberValue(arg);
    $$End
    $$CheckNumberExistance("chefEqp")
      ChefEqp = cJSON_GetNumberValue(arg);
    $$End
    $$CheckStringExistance("intituleEqp")
      intitule = cJSON_GetStringValue(arg);
    $$End
    $$CheckStringExistance("acronyme")
      acronym = cJSON_GetStringValue(arg);
    $$End
    $$CheckStringExistance("domaine")
      domaine = cJSON_GetStringValue(arg);
    $$End
  }
  
  int re = db_pg_updt_equipe(
    numEqp, 
    nNumEqp, 
    intitule, 
    ChefEqp, 
    acronym, 
    domaine
  );
  CheckDBReturn(re)
  return root;
}

cJSON* UPDATE_membre(int *status, REQUEST *Rqst)
{
  cJSON* root = handler_generateValidationJSON();
  cJSON* arg;
  char* expected;

  int id = -1, numEqp = -1 , valide = -1, supprime = -1;
  char *nomM = NULL, *prenomM = NULL, *grade= NULL, *emailM = NULL, *nmdps = NULL;
  int isAdmin = 
    __DEBUG_MODE ? 
      1 : 
      auth_check_admin(
        cJSON_GetStringValue(
          cJSON_GetObjectItemCaseSensitive(Rqst->BODY, "auth")
          )
      ) == 1;
  int isSame = isAdmin;

  if(Rqst-> BODY)
  {
    CheckNumberExistance("idM")
    id = cJSON_GetNumberValue(arg);
    isSame = isSame || auth_check_id(cJSON_GetStringValue(cJSON_GetObjectItemCaseSensitive(Rqst->BODY, "auth")), id) == 1;
    $$CheckNumberExistance("numEqp")
      if(!isAdmin)
        return handler_gen_ERR_AUTHTOKEN_NO_PERMISSION(root, status);
      numEqp = cJSON_GetNumberValue(arg);
    $$End
    $$CheckBooleanExistance("valide")
      if(!isAdmin)
        return handler_gen_ERR_AUTHTOKEN_NO_PERMISSION(root, status);
      valide = cJSON_IsTrue(arg);
    $$End
    $$CheckBooleanExistance("supprime")
      if(!isAdmin)
        return handler_gen_ERR_AUTHTOKEN_NO_PERMISSION(root, status);
      supprime = cJSON_IsTrue(arg);
    $$End
    $$CheckStringExistance("nomM");
      if(!isSame)
        return handler_gen_ERR_AUTHTOKEN_NO_PERMISSION(root, status);
      nomM = cJSON_GetStringValue(arg);
    $$End
    $$CheckStringExistance("prenomM")
      if(!isSame)
        return handler_gen_ERR_AUTHTOKEN_NO_PERMISSION(root, status);
      prenomM = cJSON_GetStringValue(arg);
    $$End
    $$CheckStringExistance("grade")
      if(!isSame)
        return handler_gen_ERR_AUTHTOKEN_NO_PERMISSION(root, status);
      grade = cJSON_GetStringValue(arg);
    $$End
    $$CheckStringExistance("emailM")
      if(!isSame)
        return handler_gen_ERR_AUTHTOKEN_NO_PERMISSION(root, status);
      emailM = cJSON_GetStringValue(arg);
    $$End
    $$CheckStringExistance("newmdps")
      if(!isSame)
        return handler_gen_ERR_AUTHTOKEN_NO_PERMISSION(root, status);
      nmdps = cJSON_GetStringValue(arg);
    CheckStringExistance("mdps")
    int i = auth_check_passwd(
      cJSON_GetStringValue(cJSON_GetObjectItemCaseSensitive(Rqst->BODY, "auth")), 
      cJSON_GetStringValue(arg)
    );
    if ( i != 1)
      return handler_gen_ERR_INVALID_ARG(root, status, "mdps", "Current Valid password");
    $$End
  }
  int re = id > -1 ? 
      db_pg_updt_membre(id, valide, supprime, numEqp, nomM, prenomM, grade, emailM, nmdps) 
      : db_pg_updt_admin(1, nmdps);
  if(re == -2 || re == -3 )
    return root;
  CheckDBReturn(re)
    if(nmdps != NULL)
      auth_change_passwd(
          cJSON_GetStringValue(cJSON_GetObjectItemCaseSensitive(Rqst->BODY, "auth")), nmdps);

  return root;
}

cJSON *UPDATE_publie(int *status, REQUEST *Rqst)
{
  cJSON* root = handler_generateValidationJSON();
  cJSON* arg;
  char* expected;

    
  int supprimer = -1, nProds = 0, nidMs = 0, nIdents = 0;
  int64_t idProd = 0;
  int *idMs = NULL;
  char *ident = NULL, *typep = NULL;
  
  char *intitule = NULL, *edition = NULL, *lieu = NULL, *volume = NULL, *interval1 = NULL;
  char *interval2 = NULL, *numPage = NULL, *identifiant = NULL;
  char *titre1 = NULL, *titre2 = NULL, *type = NULL;
  int64_t Date1 = -1, Date2 = -1;
  int npages = 0;

  int isAdmin = 
    __DEBUG_MODE ? 
      1 : 
      auth_check_admin(
        cJSON_GetStringValue(
          cJSON_GetObjectItemCaseSensitive(Rqst->BODY, "auth")
          )
      ) == 1;
  int isSame = isAdmin;

  if(Rqst->BODY)
  {
    CheckStringExistance("idProd")
    idProd = strtoll(cJSON_GetStringValue(arg), NULL, 10);

    $$CheckStringExistance("ident")
      ident = cJSON_GetStringValue(arg);
    $$End
    $$CheckBooleanExistance("supprimer")
      supprimer = cJSON_IsTrue(arg);
    $$End
    $$CheckStringExistance("typeProd")
      typep = cJSON_GetStringValue(arg);
      if(!strcmp(typep, "chapitre"))
      {
        $$CheckStringExistance("intituleChap")
        intitule = cJSON_GetStringValue(arg);
        $$End
        $$CheckStringExistance("editionChap")
        edition = cJSON_GetStringValue(arg);
        $$End
        $$CheckStringExistance("lieuPublicationChap")
        lieu = cJSON_GetStringValue(arg);
        $$End
        $$CheckStringExistance("volumeChap")
        volume = cJSON_GetStringValue(arg);
        $$End
        $$CheckStringExistance("datePublicationChap")
        Date1 = parse_time(cJSON_GetStringValue(arg));
        $$End
        $$CheckStringExistance("intervalPagesChap")
        interval1 = cJSON_GetStringValue(arg);
        $$End
      }
      else if(!strcmp(typep, "communication"))
      {
        $$CheckStringExistance("titreCom")
        titre1 = cJSON_GetStringValue(arg);
        $$End
        $$CheckStringExistance("titreManifestation")
        titre2 = cJSON_GetStringValue(arg);
        $$End
        $$CheckStringExistance("dateComDeb")
        Date1 = parse_time(cJSON_GetStringValue(arg));
        $$End
        $$CheckStringExistance("dateComFin")
        Date2 = parse_time(cJSON_GetStringValue(arg));
        $$End
        $$CheckStringExistance("lieu")
        lieu = cJSON_GetStringValue(arg);
        $$End
        $$CheckStringExistance("typeCom")
        type = cJSON_GetStringValue(arg);
        $$End
      }
      else if(!strcmp(typep, "publication"))
      {
        $$CheckStringExistance("titrePub")
        titre1 = cJSON_GetStringValue(arg);
        $$End
        $$CheckStringExistance("titreJournal")
        titre2 = cJSON_GetStringValue(arg);
        $$End
        $$CheckStringExistance("volumePub")
        volume = cJSON_GetStringValue(arg);
        $$End
        $$CheckStringExistance("intervalPagesPub")
        interval1 = cJSON_GetStringValue(arg);
        $$End
        $$CheckStringExistance("numPage")
        numPage = cJSON_GetStringValue(arg);
        $$End
        $$CheckStringExistance("datePub")
        Date1 = parse_time(cJSON_GetStringValue(arg));
        $$End
        $$CheckStringExistance("typePub")
        type = cJSON_GetStringValue(arg);
        $$End
      }
      else if(!strcmp(typep, "ouvrage"))
      {
        $$CheckStringExistance("intituleOuv")
        intitule = cJSON_GetStringValue(arg);
        $$End
        $$CheckStringExistance("editionOuv")
        edition = cJSON_GetStringValue(arg);
        $$End 
        $$CheckStringExistance("lieuOuv") 
        lieu = cJSON_GetStringValue(arg);
        $$End
        $$CheckStringExistance("volumeOuv")
        volume = cJSON_GetStringValue(arg);
        $$End
        $$CheckStringExistance("datePublicationOuv")
        Date1 = strtoll(cJSON_GetStringValue(arg), NULL, 10);
        $$End
        $$CheckNumberExistance("nbrPages")
        npages = cJSON_GetNumberValue(arg);
        $$End
      }
      else
      {
        return handler_gen_ERR_INVALID_ARG
        (
          root,
          status,
          "typeProd",
          "Type Production Must be either {chapitre, communication, publication, ouvrage} or not Mentioned to begin with."
        );
      }
    $$End 
  }
  int re;
  if(!isAdmin)
  {
  int n = 0;
  PUBLIE ** l = NULL;

  int pers[] = { auth_get_id(cJSON_GetStringValue(cJSON_GetObjectItemCaseSensitive(root, "auth"))) };
  int64_t prods[] = { idProd };
  re = db_pg_get_publie(
    &n, 
    &l, 
    pers, 
    1,
    prods,
    1,
    -1, 
    -1
  );

  if(re != 1)
    return handler_gen_ERR_DB_UNHANDLED(root, status);

  if(n!= 1)
    return handler_gen_ERR_AUTHTOKEN_NO_PERMISSION(root, status);
  }
  char * typeout = NULL;
  re = db_pg_updt_production(
    idProd, 
    supprimer, 
    ident,
    (const char **)&typeout);
  if(re != -2 && re != -3 )
    CheckDBReturn(re)

  if(typep == NULL) {
    return root;
  }
  if (typeout != NULL && strcmp(typep, typeout))
    return handler_gen_ERR_INVALID_ARG(root, status, "typeProd", "type production confusion pos1");

  if(!strcmp(typep, "chapitre")) {
    re = db_pg_updt_chapitre(
      idProd, 
      intitule, 
      edition, 
      lieu, 
      volume, 
      Date1, 
      interval1
    );
  }
  else if(!strcmp(typep, "communication")) {
    re = db_pg_updt_communication(
      idProd, 
      titre1, 
      titre2, 
      Date1, 
      Date2, 
      lieu, 
      type
    );
  }
  else if(!strcmp(typep, "publication")) {
    re = db_pg_updt_publication(
      idProd, 
      titre1, 
      titre2, 
      volume, 
      numPage, 
      interval1, 
      Date1, 
      type
    );
  }
  else if(!strcmp(typep, "ouvrage")) {
    re = db_pg_updt_ouvrage(
      idProd, 
      intitule, 
      edition, 
      lieu, 
      volume, 
      Date1, 
      npages
    );
  }
  else
    return handler_gen_ERR_INVALID_ARG(root, status, "typeProd", "type production confusion pos2");
  CheckDBReturn(re)

  return root;
}
