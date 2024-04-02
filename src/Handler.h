#ifndef HANDLER_H
#define HANDLER_H

#ifndef _GNU_SOURCE
#define _GNU_SOURCE
#endif

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <arpa/inet.h>
#include "lib/cJSON.h"
#include "vars.h"


typedef struct METHOD_t METHOD;
typedef struct ACTION_t ACTION;
typedef struct REQUEST_t REQUEST;

struct METHOD_t
{
    char *NAME;

    METHOD *NEXT;
    ACTION *SUB;
};

struct ACTION_t
{
    char *NAME;
    cJSON *(*F)(int *status, REQUEST *Request);

    ACTION *NEXT;
};
struct REQUEST_t
{
    char *METHOD;
    char *TYPE;
    char *URL;
    char *ACTION;
    cJSON *HEADERS;
    cJSON *BODY;
};

extern void handler_initialize();

extern void *handle_clients(void *arg);
extern void handle_request(int socket, REQUEST *Rqst);

extern cJSON *handler_generateInvalidationJSON(const char *Invalidity_Reason);
extern cJSON *handler_generateValidationJSON();

extern void handler_sendResponse(int socket, int status, cJSON *response);
extern void handler_sendInvalid(int socket, int status, char *Invalidity_Reason);

extern REQUEST *handler_parseHTTP(const char *Request);
extern char *handler_generateResponse(int status, const char *MIME, const char *Response);

extern METHOD *handler_getMethod(const char *Method);
extern ACTION *handler_getAction(METHOD *Method, const char *Action);
#endif
