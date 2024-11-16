#ifndef FETCH_H
#define FETCH_H

#include "../Handler.h"
#include "../lib/cJSON.h"

extern cJSON *FETCH_login(int *status, REQUEST *Rqst);
extern cJSON *FETCH_equipe(int *status, REQUEST *Rqst);
extern cJSON *FETCH_membre(int *status, REQUEST *Rqst);
extern cJSON *FETCH_publie(int *status, REQUEST *Rqst);
extern cJSON *FETCH_generate_canvas(int *status, REQUEST *Rqst);

/// TODO Fix this and gether based on Release Dates
extern cJSON *FETCH_list_pdf(int *status, REQUEST *Rqst);
extern cJSON *FETCH_list_years(int *status, REQUEST *Rqst);
#endif // !FETCH_H
