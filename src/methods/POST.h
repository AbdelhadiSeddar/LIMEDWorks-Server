#ifndef POST_H
#define POST_H

#include "../Handler.h"
#include "../lib/cJSON.h"

extern cJSON *POST_membre(int *status, REQUEST* Rqst);
extern cJSON *POST_equipe(int *status, REQUEST* Rqst);
extern cJSON *POST_publie(int* status, REQUEST* Rqst);
#endif
