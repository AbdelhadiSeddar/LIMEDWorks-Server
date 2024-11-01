#include "GET.h"
#include "../db/postgres.h"
#include "../lib/cJSON.h"

cJSON *GET_template(int *status, REQUEST* Rqst)
{
  cJSON *root = handler_generateValidationJSON();
  /*
   * Handle the Rqst 
   *
   *at the end of the handle call this :
   * */
  goto GET_FUNCTION_NAME_END;
  
  // Now define the errors: 
  // For each Error
  //
  // to call the error do 
  // goto GET_FUNCTION_NAME_ERROR;
  // the Label must be defined as fo
GET_FUNCTION_NAME_ERROR:;
  cJSON_free(root);
  //handle Error
  //Define the status code first
  *status = 400;
  // Declare the cJSON of the return.
  root = handler_generateInvalidationJSON("ERR_CODE");
  goto GET_FUNCTION_NAME_END;

  // You can define multiple errors as long as you follow the precedent path.

GET_FUNCTION_NAME_END:;
  return root;
}

cJSON *GET_server_info(int *status, REQUEST* Rqst)
{
  cJSON *root = handler_generateValidationJSON();
  
  cJSON_AddNumberToObject(root, "MAX_THREADS", __MAX_THREADS);
  cJSON_AddStringToObject(root, "DATABASE", __DB_PG_INIT ? "Initialized" : "Not Initialized");


GET_server_info_END:;
  return root;
}
cJSON *GET_kill(int *status, REQUEST* Rqst)
{
  cJSON *root = handler_generateValidationJSON();
  if(__DEBUG_MODE)
  {
    exit(EXIT_FAILURE);
  }

  cJSON_AddStringToObject(root, "result", "UNALLOWED");


GET_server_info_END:;
  return root;
}
