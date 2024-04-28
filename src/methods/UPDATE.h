#ifndef UPDATE_H
#define UPDATE_H

#include "../Handler.h"
#include "../lib/cJSON.h"

extern cJSON *UPDATE_login(int *status, REQUEST *Rqst);
extern cJSON *UPDATE_equipe(int *status, REQUEST *Rqst);
extern cJSON *UPDATE_membre(int *status, REQUEST *Rqst);
extern cJSON *UPDATE_publie(int *status, REQUEST *Rqst);

#endif // !UPDATE_H
