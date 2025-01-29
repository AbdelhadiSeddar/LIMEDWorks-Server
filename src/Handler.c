#include "Handler.h"
#include "auth.h"
#include "methods/CHECK.h"
#include "methods/GET.h"
#include "methods/OPTION.h"
#include "methods/POST.h"
#include "methods/FETCH.h"
#include "methods/UPDATE.h"
#include "lib/cJSON.h"
#include "vars.h"
#include <SNF/epoll.h>
#include <SNF/hashtable.h>
#include <stdio.h>
#include <string.h>
#include <sys/socket.h>

#define URL_SPLITTER '/'

METHOD *HEADER_METHOD = NULL;

void *handle_client(void *arg)
{
    int sock = *(int *)arg;
    char Buffer[__MAX_HEADER_SIZE], temp_buff[2];

    int i, next_stop = 0;
    for(i = 0; i < __MAX_HEADER_SIZE -1 && next_stop != 2; i++)
    {
      recv(sock, temp_buff, 1, 0);
      Buffer[i] = temp_buff[0];
      if(next_stop == 1) {
        next_stop++;
        continue;
      }
      if(i != 0 && Buffer[i - 1] == '\n' && Buffer[i] == '\r')
        next_stop = 1;
    }
    Buffer[i] = '\0'; 
    REQUEST *Rqst = handler_parseHTTPHeader(Buffer);
    if(Rqst == NULL)
    {
      handler_sendInvalid(sock, 500, ERR_INVALID_METHOD);
      return NULL;
    }
    cJSON *str = cJSON_GetObjectItem(Rqst->HEADERS, "Content-Length");
    if(str != NULL && (i = atoi(cJSON_GetStringValue(str))) != 0)
    {
      char *body = calloc(i +1 , sizeof(char));
      recv(sock, body, i, 0);
      Rqst->BODY = cJSON_Parse(body);
      free(body);
    }
    handle_request(sock, Rqst);
    free_request(Rqst);

    snf_epoll_add(sock);
    return NULL;
}

void handle_request(int socket, REQUEST *Rqst)
{ 
  if(!__AUTH_INIT)
  {
    handler_sendInvalid(socket, 500, ERR_AUTHTOKEN_UNINITIALIZED);
    return;
  }
  METHOD *meth = handler_getMethod(Rqst->METHOD);
  if(meth == NULL)
  {
    if(!is_OPTIONS(Rqst->METHOD))
      handler_sendInvalid(socket, 501, ERR_INVALID_METHOD);
    else
      OPTIONS_handle_preflight(socket);
    return;
  }
  
  if(Rqst->ACTION == NULL)
  {
    handler_sendInvalid(socket, 412, ERR_NO_ACTION);
    return;
  }


  if (!strcmp(Rqst->ACTION, "pdf") && !strcmp(Rqst->METHOD, "GET"))
  {
    handler_get_tmpfile(socket, 0, Rqst);
    return;
  }

  ACTION *act = handler_getAction(meth, Rqst->ACTION);
  if(act == NULL)
  {
    handler_sendInvalid(socket, 400, ERR_INVALID_ACTION);
    return;
  }
  if(act->F == NULL)
  {
    fprintf(stderr, "Function for %s is not defined.\n", act->NAME);
    return ;
  }
  int status = 200;

  if(act->auth && !__DEBUG_MODE)
  {
    if(Rqst->BODY == NULL)
    {
      handler_sendInvalid(socket, 400, ERR_AUTHTOKEN_NEEDED);
      return;
    }
    cJSON *arg = cJSON_GetObjectItemCaseSensitive(Rqst->BODY, "auth");
    if(arg == NULL)
    {
      handler_sendInvalid(socket, 400, ERR_AUTHTOKEN_NEEDED);
      return;
    }
    if(!cJSON_IsString(arg))
    {
      handler_sendInvalid(socket, 400, ERR_AUTHTOKEN_INVALID);
      return;
    }
    if(!auth_check_token(cJSON_GetStringValue(arg)))
    {
      handler_sendInvalid(socket, 401, ERR_AUTHTOKEN_INVALID);
      return;
    }


    if(act->auth == 2 && auth_check_admin(arg->valuestring) != 1)
    {
      handler_sendInvalid(socket, 400, ERR_AUTHTOKEN_NO_PERMISSION);
      return;
    }
  }

  cJSON *result = (act->F)(&status, Rqst);
  if(result == NULL)
  {
    fprintf(stderr, "Function for %s sent a NULL return\n", act->NAME);
    return;
  }

  handler_sendResponse(socket, status, result);
  cJSON_Delete(result);
}

void handler_get_tmpfile(int socket, int status, REQUEST *Rqst)
{
  char *url = Rqst->URL, *p1;
    p1 = strchrnul(url, '/');
    if(*p1 == '\0')
    {
      handler_sendInvalid(socket, 403, ERR_AUTHTOKEN_NEEDED);
      return;
    }
    url = p1 + 1;
  if(!__DEBUG_MODE)
  {
    char *str = calloc(40, sizeof(char));
    strncpy(str, url, 36);
    if(auth_check_admin(str) != 1)
    {
      handler_sendInvalid(socket, 403, ERR_AUTHTOKEN_NO_PERMISSION);
      return;
    }
    free(str);
  }
  p1 = strchrnul(url, '/');
  if(*p1 == '\0')
  {
    handler_sendInvalid(socket, 400, ERR_FILENAME_MISSNG);
    return;
  }
  url = p1 + 1;
  char *str = calloc(strlen(TMP_PATH) + strlen(url) + 5, sizeof(char));
  strcpy(str, TMP_PATH);
  strncat(str, url, strchrnul(url, '/') - url);

  FILE *f = fopen(str, "r");
  if(f == NULL)
  {
    handler_sendInvalid(socket, 404, ERR_FILENOTFOUND);
    return;
  }
  fseek(f, 0, SEEK_END);
  long len = ftell(f);
  rewind(f);
  

  
  char *re = calloc(__MAX_HEADER_SIZE + 5, sizeof(char));
  snprintf(re, __MAX_HEADER_SIZE,
             "HTTP/1.1 %d %s\r\n"
             "Access-Control-Allow-Origin: https://%s \r\n"
             "Content-Type: application/pdf\r\n"
             "Content-Disposition: attachment; filename=\"%s\"\r\n"
             "Accept-Ranges: none\r\n"
             "Content-length: %lu\r\n\r\n"
             ,
             200, getStatusText(200),
             __FRONT_URL,
             url, len);
  free(str);
  if(send(socket, re, strlen(re), MSG_NOSIGNAL)< 0)
  {
    fclose(f);
    return;
  }
  free(re);
  
  char cnf[2];
  for(long i = 0 ; i < len; i++)
  {
    fread((unsigned char *)cnf, sizeof(char), 1, f);

    if(send(socket, cnf, 1, MSG_NOSIGNAL)< 0)
    {
    fclose(f);
      return;
    }
  }
    fclose(f);
  return;
}

void handler_sendResponse(int socket, int status, cJSON *Response)
{
  if (socket < 0 && Response == NULL)
    return;
  char * json = cJSON_Print(Response);
  
  char * req = handler_generateResponse(
      status,
      "application/json",
      json);
  free(json);
  send(
    socket,
    req,
    strlen(req),
    MSG_NOSIGNAL);
  free(req);
}

cJSON *handler_generateInvalidationJSON(const char *Invalidity_Reason)
{
  cJSON *root = cJSON_CreateObject();
  cJSON_AddStringToObject(root, "status", "ERROR");
  cJSON_AddStringToObject(root, "errcode", Invalidity_Reason);
  return root;
}

cJSON *handler_generateValidationJSON()
{
  cJSON *root = cJSON_CreateObject();
  cJSON_AddStringToObject(root, "status", "OK");
  return root;
}

cJSON* handler_gen_ERR_MISSING_ARG(cJSON *root, int *status, const char* arg)
{
  if(root != NULL)
    cJSON_Delete(root);

  *status = 400;
  root = handler_generateInvalidationJSON(ERR_MISSING_ARGUMENTS);
  cJSON_AddItemToObject(root, "arg", cJSON_CreateString(arg));
  return root;
}
cJSON* handler_gen_ERR_INVALID_ARG(cJSON *root, int *status, const char* arg, const char* expected)
{
  if(root != NULL)
    cJSON_Delete(root);

  *status = 400;
  root = handler_generateInvalidationJSON(ERR_INVALID_ARGUMENTS);
  cJSON_AddItemToObject(root, "arg", cJSON_CreateString(arg));
  cJSON_AddItemToObject(root, "expected", cJSON_CreateString(expected));
  return root;
}
cJSON* handler_gen_ERR_EXISTS_ARGUMENTS(cJSON* root, int *status, const char* arg)
{
  if(root != NULL)
    cJSON_Delete(root);

  *status = 400;
  root = handler_generateInvalidationJSON(ERR_EXISTS_ARGUMENTS);
  cJSON_AddItemToObject(root, "arg", cJSON_CreateString(arg));
  return root;
}
cJSON* handler_gen_ERR_NOEXISTS_ARGUMENTS(cJSON* root, int *status, const char* arg)
{
  if(root != NULL)
    cJSON_Delete(root);

  *status = 400;
  root = handler_generateInvalidationJSON(ERR_NOEXISTS_ARGUMENTS);
  cJSON_AddItemToObject(root, "arg", cJSON_CreateString(arg));
  return root;
}
cJSON* handler_gen_ERR_DB_UNINITIALIZED(cJSON *root, int *status)
{
  if(root != NULL)
    cJSON_Delete(root);

  *status = 500;
  root = handler_generateInvalidationJSON(ERR_DB_UNINITIALIZED);
  return root;
}
cJSON* handler_gen_ERR_DB_CON_GET_FAIL(cJSON *root, int *status)
{
  if(root != NULL)
    cJSON_Delete(root);

  *status = 500;
  root = handler_generateInvalidationJSON(ERR_DB_CON_GET_FAIL);
  return root;
}
cJSON* handler_gen_ERR_DB_UNHANDLED(cJSON *root, int *status)
{
  if(root != NULL)
    cJSON_Delete(root);

  *status = 500;
  root = handler_generateInvalidationJSON(ERR_DB_UNHANDLED);
  return root;
}
cJSON* handler_gen_ERR_DB_QUERY_FAIL(cJSON *root, int *status)
{
  if(root != NULL)
    cJSON_Delete(root);

  *status = 500;
  root = handler_generateInvalidationJSON(ERR_DB_QUERY_FAIL);
  return root;
}
cJSON* handler_gen_ERR_DB_QUERY_EMPTY(cJSON *root, int *status)
{
  if(root != NULL)
    cJSON_Delete(root);

  *status = 500;
  root = handler_generateInvalidationJSON(ERR_DB_QUERY_FAIL);
  return root;
}
cJSON* handler_gen_ERR_DB_NOT_FOUND(cJSON* root, int *status)
{
  if(root != NULL)
    cJSON_Delete(root);

  *status = 500;
  root = handler_generateInvalidationJSON(ERR_DB_NOT_FOUND);
  return root;
}
cJSON* handler_gen_ERR_AUTHTOKEN_NEEDED(cJSON *root, int *status)
{
  if(root != NULL)
    cJSON_Delete(root);

  *status = 403;
  root = handler_generateInvalidationJSON(ERR_AUTHTOKEN_NEEDED);
  return root;
}
cJSON* handler_gen_ERR_AUTHTOKEN_GET_FAIL(cJSON *root, int *status)
{
  if(root != NULL)
    cJSON_Delete(root);

  *status = 500;
  root = handler_generateInvalidationJSON(ERR_AUTHTOKEN_GET_FAIL);
  return root;
}
cJSON* handler_gen_ERR_AUTHTOKEN_INVALID(cJSON *root, int *status)
{
  if(root != NULL)
    cJSON_Delete(root);

  *status = 403;
  root = handler_generateInvalidationJSON(ERR_AUTHTOKEN_INVALID);
  return root;
}
cJSON* handler_gen_ERR_AUTHTOKEN_DIED(cJSON *root, int *status)
{
  if(root != NULL)
    cJSON_Delete(root);

  *status = 410;
  root = handler_generateInvalidationJSON(ERR_AUTHTOKEN_DIED);
  return root;
}
cJSON* handler_gen_ERR_AUTHTOKEN_UNINITIALIZED(cJSON *root, int *status)
{
  if(root != NULL)
    cJSON_Delete(root);

  *status = 500;
  root = handler_generateInvalidationJSON(ERR_AUTHTOKEN_UNINITIALIZED);
  return root;
}
cJSON* handler_gen_ERR_AUTHTOKEN_NO_PERMISSION(cJSON *root, int *status)
{
  if(root != NULL)
    cJSON_Delete(root);

  *status = 403;
  root = handler_generateInvalidationJSON(ERR_AUTHTOKEN_NO_PERMISSION);
  return root;
}
void handler_sendInvalid(int socket, int status, char *Invalidity_Reason)
{
    cJSON *root = handler_generateInvalidationJSON(Invalidity_Reason);
    handler_sendResponse(socket, status, root);
    cJSON_free(root);
}

REQUEST *handler_parseHTTPHeader(const char *Request)
{
  if (Request == NULL)
    return NULL;
  printf("\n\n%s\n\n", Request);
  REQUEST *re = calloc(1, sizeof(REQUEST));
  re->HEADERS = cJSON_CreateObject();
  char *ptra;
  char *ptrb;
  char *ptrc;
  int len;

  ptra = strchr(Request, ' ');
  if (ptra == NULL)
    return NULL;
  len = (int)(ptra - Request);
  re->METHOD = calloc(len + 1, sizeof(char));
  strncpy(re->METHOD, Request, len);
  ptrb = ptra + 2;
  ptra = strchr(ptrb, ' ');
  if (ptra == NULL)
    return NULL;
  len = (int)(ptra - ptrb);
  re->URL = calloc(len + 1, sizeof(char));
  strncpy(re->URL, ptrb, len);

  ptrc = ptrb;
  ptrb = (ptra = re->URL);
  if (strlen(ptra) < 1)
  {
    re->ACTION = NULL;
    goto end_parseHTTPRequest;
  }
  ptra = strchrnul(ptrb, URL_SPLITTER);
  len = (int)(ptra - ptrb);
  re->ACTION = calloc(len +1, sizeof(char));
  strncpy(re->ACTION, ptrb, len);

  // Getting Headers and save them in a cJSON.
  ptra = strchrnul(ptrc, '\n');
  while (*ptra != '\0')
  {
    ptra++;
    ptrb = ptra;
    ptrc = strchrnul(ptrb, '\n');
    ptra = strchrnul(ptrb, ':');
    //Check that the ':' belongs on the same line.
    if(ptrc < ptra)
    {
      ptra = ptrc;
      break;
    }
    len = (int)(ptra - ptrb);
    char *Title = calloc(len +1, sizeof(char));
    strncpy(Title, ptrb, len);

    ptrb = ptra +2;
    ptra = strchrnul(ptrb, '\r');
    len = (int)(ptra - ptrb);
    char *Value = calloc(len +1, sizeof(char));
    strncpy(Value, ptrb, len);

    cJSON_AddStringToObject(re->HEADERS, Title, Value);
    free(Title);
    free(Value);

    ptra++;
  }
end_parseHTTPRequest:;
    return re;
}
char *getStatusText(int Status)
{
    switch (Status)
    {
    case 100:
        return "Continue";
    case 101:
        return "Switching protocols";
    case 102:
        return "Processing";
    case 103:
        return "Early Hints";
    case 200:
        return "OK";
    case 201:
        return "Created";
    case 202:
        return "Accepted";
    case 203:
        return "Non-Authoritative Information";
    case 204:
        return "No Content";
    case 205:
        return "Reset Content";
    case 206:
        return "Partial Content";
    case 207:
        return "Multi-Status";
    case 208:
        return "Already Reported";
    case 226:
        return "IM Used";
    case 300:
        return "Multiple Choices";
    case 301:
        return "Moved Permanently";
    case 302:
        return "Found";
    case 303:
        return "See Other";
    case 304:
        return "Not Modified";
    case 305:
        return "Use Proxy";
    case 307:
        return "Temporary Redirect";
    case 308:
        return "Permanent Redirect";
    case 400:
        return "Bad Request";
    case 401:
        return "Unauthorized";
    case 402:
        return "Payment Required";
    case 403:
        return "Forbidden";
    case 404:
        return "Not Found";
    case 405:
        return "Method Not Allowed";
    case 406:
        return "Not Acceptable";
    case 407:
        return "Proxy Authentication Required";
    case 408:
        return "Request Timeout";
    case 409:
        return "Conflict";
    case 410:
        return "Gone";
    case 411:
        return "Length Required";
    case 412:
        return "Precondition Failed";
    case 413:
        return "Content Too Large";
    case 414:
        return "URI Too Long";
    case 415:
        return "Unsupported Media Type";
    case 416:
        return "Range Not Satisfiable";
    case 417:
        return "Expectation Failed";
    case 418:
        return "I'm a teapot";
    case 421:
        return "Misdirected Request";
    case 422:
        return "Unprocessable Content";
    case 423:
        return "Locked";
    case 424:
        return "Failed Dependency";
    case 425:
        return "Too Early";
    case 426:
        return "Upgrade Required";
    case 428:
        return "Precondition Required";
    case 429:
        return "Too Many Requests";
    case 431:
        return "Request Header Fields Too Large";
    case 451:
        return "Unavailable For Legal Reasons";
    case 500:
        return "Internal Server Error";
    case 501:
        return "Not Implemented";
    case 502:
        return "Bad Gateway";
    case 503:
        return "Service Unavailable";
    case 504:
        return "Gateway Timeout";
    case 505:
        return "HTTP Version Not Supported";
    case 506:
        return "Variant Also Negotiates";
    case 507:
        return "Insufficient Storage";
    case 508:
        return "Loop Detected";
    case 510:
        return "Not Extended";
    case 511:
        return "Network Authentication Required";

    default:
        return "IDK";
    }
}

char *handler_generateResponse(int status, const char *MIME, const char *Response)
{
    char *re = calloc(__MAX_HEADER_SIZE + strlen(Response) +1 , sizeof(char));

    snprintf(re, __MAX_HEADER_SIZE + strlen(Response),
             "HTTP/1.1 %d %s\r\n"
             "Access-Control-Allow-Origin: https://%s \r\n"
             "Accept-Ranges: none\r\n"
             "Content-Type: %s\r\n"
             "Content-length: %lu\r\n\r\n"
             "%s",
             status, getStatusText(status),
             __FRONT_URL,
             MIME, strlen(Response), Response);
    return re;
}

METHOD *handler_getMethod(const char *Method)
{
  METHOD * M  = HEADER_METHOD;
  while(M != NULL)
  {
    if(!strcmp(M->NAME, Method))
    {
      return M;
    }
    M = M->NEXT;
  }
  return NULL;
}

ACTION *handler_getAction(METHOD *Method, const char *Action)
{
  if(NULL != Method)
  {
    ACTION *A = Method->SUB;
    while(NULL != A)
    {
      if(!strcmp(A->NAME, Action))
      {
        return A;
      }
      A = A->NEXT;
    }
  }
  return NULL;
}

void free_request(REQUEST * Req)
{
  if(Req == NULL)
    return;
  free(Req->METHOD);
  free(Req->URL);
  free(Req->ACTION);
  cJSON_Delete(Req->BODY);
  cJSON_Delete(Req->HEADERS);

  free(Req);
}

void handler_initialize()
{
  if(HEADER_METHOD != NULL)
    return;

  METHOD *M, *POINTER_M;
  ACTION *A, *POINTER_A;

  /// NOTE: "OPTION" Method will not be handled in the same way as the other methods, 
  /// but handled automatically if detected. so do not add it below !!
  __HANDLED_METHODS = "GET, POST, FETCH, CHECK, UPDATE, OPTIONS";
  /// Defnition de "GET" ACTIONS 
  M = calloc(1, sizeof(METHOD));
 
  M->NAME = "GET";
  {
    A = calloc(1, sizeof(ACTION));
    A->NAME = "server_info";
    A->F = GET_server_info;
    A->auth = 0 ;

    POINTER_A = A;

    A = calloc(1, sizeof(ACTION));
    A->NAME = "kill";
    A->F = GET_kill;
    A->auth = 0 ;
    A->NEXT = POINTER_A;



    POINTER_A = A;
    /*
     * Only Since it's the first pointer.
     * */
    M->SUB = POINTER_A;
  }

  POINTER_M = M;

  //Only Because it is the first Method
  HEADER_METHOD = POINTER_M;
  
  M = calloc(1, sizeof(METHOD));
  M->NAME = "POST";
  {
    A = calloc(1, sizeof(ACTION));
    A->NAME = "membre";
    A->F = POST_membre;
    A->auth = 0;
    POINTER_A = A;
    
    A = calloc(1, sizeof(ACTION));
    A->NAME = "equipe";
    A->F = POST_equipe;
    A ->NEXT = POINTER_A;
    A->auth =   2; 
    POINTER_A = A;

    A = calloc(1, sizeof(ACTION));
    A->NAME = "publie";
    A->F = POST_publie;
    A->auth = 1;
    A ->NEXT = POINTER_A;
    POINTER_A = A;
    
    M->SUB = POINTER_A;
  }
  POINTER_M ->NEXT = M;
  POINTER_M = M;

  M = calloc(1, sizeof(METHOD));
  M->NAME = "FETCH";
  {
    A = calloc(1, sizeof(ACTION));
    A->NAME = "login";
    A->F = FETCH_login;
    A->auth =  0;
    POINTER_A = A;
    
    A = calloc(1, sizeof(ACTION));
    A->NAME = "equipe";
    A->F = FETCH_equipe;
    A->auth = 1;
    A ->NEXT = POINTER_A;
    POINTER_A = A;

    A = calloc(1, sizeof(ACTION));
    A->NAME = "membre";
    A->F = FETCH_membre;
    A->auth = 1;
    A ->NEXT = POINTER_A;
    POINTER_A = A;

    A = calloc(1, sizeof(ACTION));
    A->NAME = "publie";
    A->F = FETCH_publie;
    A->auth = 1;
    A ->NEXT = POINTER_A;
    POINTER_A = A;
    
    A = calloc(1, sizeof(ACTION));
    A->NAME = "generate_canvas";
    A->F = FETCH_generate_canvas;
    A->auth = 2;
    A ->NEXT = POINTER_A;
    POINTER_A = A;

    A = calloc(1, sizeof(ACTION));
    A->NAME = "list_pdf";
    A->F = FETCH_list_pdf;
    A->auth = 2;
    A ->NEXT = POINTER_A;
    POINTER_A = A;

    A = calloc(1, sizeof(ACTION));
    A->NAME = "list_years";
    A->F = FETCH_list_years;
    A->auth = 2;
    A ->NEXT = POINTER_A;
    POINTER_A = A;

    M->SUB = POINTER_A;
  }
  POINTER_M ->NEXT = M;
  POINTER_M = M;

  M = calloc(1, sizeof(METHOD));
  M->NAME = "CHECK";
  {
    A = calloc(1, sizeof(ACTION));
    A->NAME = "auth";
    A->F = CHECK_auth;
    A->auth = 0;
    POINTER_A = A;
    
    A = calloc(1, sizeof(ACTION));
    A->NAME = "mdps";
    A->F = CHECK_mdps;
    A ->NEXT = POINTER_A;
    A->auth = 0;
    POINTER_A = A;

    A = calloc(1, sizeof(ACTION));
    A->NAME = "isadmin";
    A->F = CHECK_isadmin;
    A->auth = 0;
    A ->NEXT = POINTER_A;
    POINTER_A = A;
    
    M->SUB = POINTER_A;
  }
  POINTER_M ->NEXT = M;
  POINTER_M = M;

  M = calloc(1, sizeof(METHOD));
  M->NAME = "UPDATE";
  {    
    A = calloc(1, sizeof(ACTION));
    A->NAME = "equipe";
    A->F = UPDATE_equipe;
    A->auth = 2;
    A ->NEXT = POINTER_A;
    POINTER_A = A;

    A = calloc(1, sizeof(ACTION));
    A->NAME = "membre";
    A->F = UPDATE_membre;
    A->auth = 1;
    A ->NEXT = POINTER_A;
    POINTER_A = A;

    A = calloc(1, sizeof(ACTION));
    A->NAME = "publie";
    A->F = UPDATE_publie;
    A->auth = 1;
    A ->NEXT = POINTER_A;
    POINTER_A = A;
     
    M->SUB = POINTER_A;
  }
  POINTER_M ->NEXT = M;
  POINTER_M = M;
}
