#ifndef CHECK_H
#define CHECK_H

#include "../Handler.h"
#include "../lib/cJSON.h"

extern cJSON *CHECK_auth(int *status, REQUEST* Rqst);
extern cJSON *CHECK_mdps(int *status, REQUEST* Rqst);
extern cJSON *CHECK_isadmin(int *status, REQUEST* Rqst);

#endif // !CHECK_H
