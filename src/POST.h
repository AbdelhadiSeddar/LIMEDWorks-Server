#ifndef POST_H
#define POST_H

#include "Handler.h"
#include "lib/cJSON.h"

extern cJSON *POST_new_client(int *status, REQUEST* Rqst);

#endif
