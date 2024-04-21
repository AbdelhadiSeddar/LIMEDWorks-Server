#include "CHECK.h"
#include "../auth.h"

cJSON *CHECK_auth(int *status, REQUEST* Rqst)
{
  cJSON *root = handler_generateValidationJSON();
  cJSON *arg;
  char *expected;

  CheckStringExistance("auth")
  char *auth = cJSON_GetStringValue(arg);

  int re = auth_check_token(auth);
  if(re <= 0)
    return handler_gen_ERR_AUTHTOKEN_INVALID(root, status);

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

  int re = auth_check_token(auth);
  if(re <= 0)
    return handler_gen_ERR_AUTHTOKEN_INVALID(root, status);

  re = auth_check_passwd(auth, mdps);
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

  int re = auth_check_token(auth);
  if(re <= 0)
    return handler_gen_ERR_AUTHTOKEN_INVALID(root, status);

  re = auth_check_admin(auth);
  if (re <= 0)
    return handler_gen_ERR_AUTHTOKEN_INVALID(root, status);

  cJSON_AddItemToObject(root, "admin", re == 1 ? cJSON_CreateTrue() : cJSON_CreateFalse());
  return root;
}


