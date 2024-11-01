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

#include "gen/gen_canva_html.h"
#include "gen/gen_canva_pdf.h"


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
    int auth;  

    ACTION *NEXT;
};
struct REQUEST_t
{
    char *METHOD;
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

extern cJSON* handler_gen_ERR_MISSING_ARG(cJSON* root, int *status, const char* arg);
extern cJSON* handler_gen_ERR_INVALID_ARG(cJSON* root, int *status, const char* arg, const char* expected);
extern cJSON* handler_gen_ERR_EXISTS_ARGUMENTS(cJSON* root, int *status, const char* arg);
extern cJSON* handler_gen_ERR_NOEXISTS_ARGUMENTS(cJSON* root, int *status, const char* arg);
extern cJSON* handler_gen_ERR_DB_UNINITIALIZED(cJSON* root, int *status);
extern cJSON* handler_gen_ERR_DB_CON_GET_FAIL(cJSON* root, int *status);
extern cJSON* handler_gen_ERR_DB_UNHANDLED(cJSON* root, int *status);
extern cJSON* handler_gen_ERR_DB_QUERY_FAIL(cJSON* root, int *status);
extern cJSON* handler_gen_ERR_DB_QUERY_EMPTY(cJSON *root, int *status);
extern cJSON* handler_gen_ERR_DB_NOT_FOUND(cJSON* root, int *status);
extern cJSON* handler_gen_ERR_AUTHTOKEN_GET_FAIL(cJSON *root, int *status);
extern cJSON* handler_gen_ERR_AUTHTOKEN_INVALID(cJSON *root, int *status);
extern cJSON* handler_gen_ERR_AUTHTOKEN_DIED(cJSON *root, int *status);
extern cJSON* handler_gen_ERR_AUTHTOKEN_UNINITIALIZED(cJSON *root, int *status);
extern cJSON* handler_gen_ERR_AUTHTOKEN_NO_PERMISSION(cJSON *root, int *status);

extern void handler_get_tmpfile(int socket, int status, REQUEST *Rqst);

extern void handler_sendResponse(int socket, int status, cJSON *response);
extern void handler_sendInvalid(int socket, int status, char *Invalidity_Reason);
extern void handler_sendFile(int socket, int status, int len, const unsigned char *cont, char *title);

extern REQUEST *handler_parseHTTP(const char *Request);
extern char *handler_generateFileResponse(int status, const char *MIME, long size, const unsigned char *Content, const char *FileName);
extern char *handler_generateResponse(int status, const char *MIME, const char *Response);

extern METHOD *handler_getMethod(const char *Method);
extern ACTION *handler_getAction(METHOD *Method, const char *Action);
#define CheckExistance(A) ((arg = cJSON_GetObjectItemCaseSensitive(Rqst->BODY, A)) != NULL)

#define CheckStringExistance(A) \
if(!CheckExistance(A)) \
  return handler_gen_ERR_MISSING_ARG(root, status, A); \
if(!cJSON_IsString(arg)) \
  return handler_gen_ERR_INVALID_ARG(root, status, A, "Must be a String");

#define CheckNumberExistance(A) \
if(!CheckExistance(A)) \
  return handler_gen_ERR_MISSING_ARG(root, status, A); \
if(!cJSON_IsNumber(arg)) \
  return handler_gen_ERR_INVALID_ARG(root, status, A, "Must be a Number");
#define CheckArrayExistance(A) \
if(!CheckExistance(A)) \
  return handler_gen_ERR_MISSING_ARG(root, status, A); \
if(!cJSON_IsArray(arg)) \
  return handler_gen_ERR_INVALID_ARG(root, status, A, "Must be an Array");

#define $$CheckExistance(A) do { \
  if(!CheckExistance(A)) \
    break;

#define $$CheckStringExistance(A) $$CheckExistance(A) \
  if(!cJSON_IsString(arg)) \
    break;

#define $$CheckNumberExistance(A) $$CheckExistance(A) \
  if(!cJSON_IsNumber(arg)) \
    break;

#define $$CheckArrayExistance(A) $$CheckExistance(A) \
  if(!cJSON_IsArray(arg)) \
    break;

#define $$CheckBooleanExistance(A) $$CheckExistance(A) \
  if(!cJSON_IsBool(arg)) \
    break;

#define $$End } while (0);

#define CheckDBReturn(re) \
  switch (re) { \
    case -4: \
      return handler_gen_ERR_DB_NOT_FOUND(root, status); \
    case -3:\
      return handler_gen_ERR_DB_QUERY_FAIL(root, status); \
    case -2: \
      return handler_gen_ERR_DB_QUERY_EMPTY(root, status); \
    case -1:\
      return handler_gen_ERR_DB_CON_GET_FAIL(root, status); \
    case 0: \
      return handler_gen_ERR_DB_UNHANDLED(root, status); \
    default: \
      break; \
  }


void free_request(REQUEST *);


#endif
