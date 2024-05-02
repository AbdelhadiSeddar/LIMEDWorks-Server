#include "CHECK.h"
#include "../db/postgres.h"
#include "../auth.h"

cJSON *CHECK_auth(int *status, REQUEST* Rqst)
{
  cJSON *root = handler_generateValidationJSON();
  cJSON *arg;
  char *expected;

  CheckStringExistance("auth")
  char *auth = cJSON_GetStringValue(arg);

  int re;
  int id = auth_get_id(auth);
  int isadmind = auth_check_admin(auth);
  if(id <= 0) {
    if(isadmind <= 0)
      return handler_gen_ERR_AUTHTOKEN_INVALID(root, status);
    else {
      cJSON_AddItemToObject(root, "admin", cJSON_CreateTrue());
      return root;
    }
  } 
  int idM[] = { id };
  int n = 0;
  PERSONNE ** l = NULL;

  re = db_pg_get_membre(
    &n, 
    &l, 
    idM, 
    1, 
    -1, 
    -1,
    -2, 
    NULL, 
    NULL, 
    NULL, 
    NULL, 
    NULL
  );
  if(!n)
    return handler_gen_ERR_AUTHTOKEN_INVALID(root, status);
  CheckDBReturn(re);

  cJSON_AddItemToObject(root, "admin", cJSON_CreateFalse());
  cJSON* obj = cJSON_CreateObject();

  cJSON_AddItemToObject(obj, "idPers", cJSON_CreateNumber(l[0]->ID));
  cJSON_AddItemToObject(obj, "numEqp", cJSON_CreateNumber(l[0]->IDEq));
  cJSON_AddItemToObject(obj, "nomM", cJSON_CreateString(l[0]->NOM));
  cJSON_AddItemToObject(obj, "prenomM", cJSON_CreateString(l[0]->PRENOM));
  cJSON_AddItemToObject(obj, "grade", cJSON_CreateString(l[0]->GRADE));
  cJSON_AddItemToObject(obj, "emailM", cJSON_CreateString(l[0]->EMAIL));
  
  cJSON_AddItemToObject(root, "info", obj);
  return root;
}

cJSON *CHECK_mdps(int *status, REQUEST* Rqst)
{
  cJSON *root = handler_generateValidationJSON();
  cJSON *arg;
  char *expected;

  CheckStringExistance("auth")
  char *auth = cJSON_GetStringValue(arg);

  CheckStringExistance("mdps")
  char *mdps = cJSON_GetStringValue(arg);

  int re = auth_check_passwd(auth, mdps);
  if (re <= 0)
    return handler_gen_ERR_AUTHTOKEN_INVALID(root, status);

  cJSON_AddItemToObject(root, "valid", re == 1 ? cJSON_CreateTrue() : cJSON_CreateFalse());
  return root;
}

cJSON *CHECK_isadmin(int *status, REQUEST* Rqst)
{
  cJSON *root = handler_generateValidationJSON();
  cJSON *arg;
  char *expected;

  CheckStringExistance("auth")
  char *auth = cJSON_GetStringValue(arg);

  int re = auth_check_admin(auth);
  if (re <= 0)
    return handler_gen_ERR_AUTHTOKEN_INVALID(root, status);

  cJSON_AddItemToObject(root, "admin", re == 1 ? cJSON_CreateTrue() : cJSON_CreateFalse());
  return root;
}


