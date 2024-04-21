#ifndef FETCH_H
#define FETCH_H

#include "../Handler.h"
#include "../lib/cJSON.h"

extern cJSON *FETCH_login(int *status, REQUEST *Rqst);
extern cJSON *FETCH_equipe(int *status, REQUEST *Rqst);
extern cJSON *FETCH_membre(int *status, REQUEST *Rqst);
extern cJSON *FETCH_publie(int *status, REQUEST *Rqst);

#endif // !FETCH_H
