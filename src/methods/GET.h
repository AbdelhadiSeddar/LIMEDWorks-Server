#ifndef GET_H
#define GET_H

#include "../server.h"

extern cJSON *GET_server_info(int *status, REQUEST *Rqst);

extern cJSON *GET_PDF(int *status, REQUEST *Rqst);
extern cJSON *GET_kill(int *status, REQUEST* Rqst);
#endif // DEBUG
