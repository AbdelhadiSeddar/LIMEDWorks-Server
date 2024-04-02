#include "POST.h"
#include "vars.h"

cJSON *POST_new_client(int* status, REQUEST* Rqst)
{
  cJSON *root = handler_generateValidationJSON();
  /// Handle New Client.
  goto POST_new_client_END;
  
POST_new_client_MISSING_ARG:;
  cJSON_free(root);
  *status = 400;
  root = handler_generateInvalidationJSON(ERR_MISSING_ARGUMENTS);
  goto POST_new_client_END;


POST_new_client_END:;
  return root;
}

