#include "vars.h"
#include "lib/cJSON.h"
#include <asm-generic/errno-base.h>
#include <errno.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#define __GNU_SOURCE
#define __USE_GNU
#include <string.h>
#include <strings.h>
#include "lib/tinydir.h"

int _PORT = 3414;
int _MAX_QUEUE = 1000;
int __MAX_THREADS = 4;

char *__FRONT_URL = "api.abdelhadiseddar.com"; 

int __MAX_HEADER_SIZE = 4096;
int __MAX_FILE_SIZE = 8192 * 1024;
char *__HANDLED_METHODS = "";

int   __MAX_LOGINS = 200;

char *__DB_URL      = "postgres-db";
int   __DB_PORT     = 5432;
char *__DB_DATABASE = "LIMEDWorks";
char *__DB_USERNAME = "CLIENT";
char *__DB_PASSWORD = "PASSWORD";

char *__PDF_TITLE = "Productions-Scientifiques";

int __DEBUG_MODE = 0;

cJSON* vars_get_JSON_var(cJSON* root, const char* name)
{
  cJSON *re = cJSON_GetObjectItem(root, name);
  if(re == NULL)
  {
    fprintf(stderr, "Config Variable \"%s\" Undefined\n", name);
    exit(EXIT_FAILURE);
  }
  return re;
}

void vars_default()
{
  cJSON *root = cJSON_CreateObject();

  cJSON_AddItemToObject(root, "Frontend URL", cJSON_CreateString(__FRONT_URL));
  cJSON_AddItemToObject(root, "API-Server Port", cJSON_CreateNumber(_PORT));
  cJSON_AddItemToObject(root, "API-Server Max Queue", cJSON_CreateNumber(_MAX_QUEUE));
  cJSON_AddItemToObject(root, "API-Server Max Allowed Threads", cJSON_CreateNumber(__MAX_THREADS));
  cJSON_AddItemToObject(root, "Max Logins", cJSON_CreateNumber(__MAX_LOGINS));
  cJSON_AddItemToObject(root, "Database URL", cJSON_CreateString(__DB_URL));
  cJSON_AddItemToObject(root, "Database Port", cJSON_CreateNumber(__DB_PORT));
  cJSON_AddItemToObject(root, "Database Name", cJSON_CreateString(__DB_DATABASE));
  cJSON_AddItemToObject(root, "Database Username", cJSON_CreateString(__DB_USERNAME));
  cJSON_AddItemToObject(root, "Database Password", cJSON_CreateString(__DB_PASSWORD));
  cJSON_AddItemToObject(root, "PDF Title", cJSON_CreateString(__PDF_TITLE));

  FILE *f = fopen(CONFIG, "w+");
  if(f == NULL)
  {
    fprintf(stderr, "Unable to write default config\n");
    exit(EXIT_FAILURE);
  }
  char *out = cJSON_Print(root);
  fwrite(out, 1, strlen(out), f);

  free(out);
  cJSON_Delete(root);
}

void vars_load()
{
  if(__DEBUG_MODE)
  {
    fprintf(stderr, "Running on debug mode. AUTHENTIFICATION SYSTEM IS DOWN\n");
  }
  FILE *f = fopen(CONFIG , "r+");
  if(f == NULL)
  {
    if(errno == ENOENT)
    {
      vars_default();
      fprintf(stderr, "Config was not found, A default config has been generated at "CONFIG"\n");
    } 
    else
      fprintf(stderr, "Failed to Open config : "CONFIG"(Are you not root?)\n");

    exit(EXIT_FAILURE);
  }
  fseek(f, 0, SEEK_END);
  long len = ftell(f);
  rewind(f);

  char* cnf = calloc(len+1, sizeof(char));
  fread(cnf, len, 1, f);

  cJSON* root = cJSON_Parse(cnf);
  free(cnf);
  if(root == NULL)
  {
    fprintf(stderr, "Error while parsing Config, Check missspellings!\n");
    exit(EXIT_FAILURE);
  }
  cJSON* c = vars_get_JSON_var(root, "Frontend URL");
  if(!cJSON_IsString(c))
  {
    fprintf(stderr, "Variable \"Frontend URL\" must be an integer\n");
    exit(EXIT_FAILURE);
  }
  __FRONT_URL = calloc(strlen(c->valuestring) + 1, sizeof(char));
  strcpy(__FRONT_URL, c->valuestring);
  c = vars_get_JSON_var(root, "API-Server Port");
  if(!cJSON_IsNumber(c))
  {
    fprintf(stderr, "Variable \"API-Server Port\" must be an integer\n");
    exit(EXIT_FAILURE);
  }
  _PORT = c->valueint;
  c = vars_get_JSON_var(root, "API-Server Max Queue");
  if(!cJSON_IsNumber(c))
  {
    fprintf(stderr, "Variable \"API-Server Max Queue\" must be an integer\n");
    exit(EXIT_FAILURE);
  }
  _MAX_QUEUE = c->valueint;

  c = vars_get_JSON_var(root, "API-Server Max Allowed Threads");
  if(!cJSON_IsNumber(c))
  {
    fprintf(stderr, "Variable \"API-Server Max Allowed Threads\" must be an integer\n");
    exit(EXIT_FAILURE);
  }
  __MAX_THREADS = c->valueint;
  if(__MAX_THREADS < 3)
  {
    fprintf(stderr, "Valiable \"API-Server Max Allowed Threads\"'s Value Must be >= 3\n");
    exit(EXIT_FAILURE);
  }

  c = vars_get_JSON_var(root, "Max Logins");
  if(!cJSON_IsNumber(c))
  {
    fprintf(stderr, "Variable \"Max Logins\" must be an integer\n");
    exit(EXIT_FAILURE);
  }
  __MAX_LOGINS = c->valueint;
  if(__MAX_LOGINS < 200)
  {
    fprintf(stderr, "Valiable \"Max Logins\"'s Value Must be >= 200 \n");
    exit(EXIT_FAILURE);
  }

  
  c = vars_get_JSON_var(root, "Database URL");
  if(!cJSON_IsString(c))
  {
    fprintf(stderr, "Variable \"Database URL\" must be a string\n");
    exit(EXIT_FAILURE);
  }
  __DB_URL = calloc(strlen(c->valuestring) +1, sizeof(char));
  strcpy(__DB_URL, c->valuestring);

  c = vars_get_JSON_var(root, "Database Port");
  if(!cJSON_IsNumber(c))
  {
    fprintf(stderr, "Variable \"Database Port\" must be an integer\n");
    exit(EXIT_FAILURE);
  }
  __DB_PORT = c->valueint;

  c= vars_get_JSON_var(root, "Database Name");
  if(!cJSON_IsString(c))
  {
    fprintf(stderr, "Variable \"Database Name\" must be a string\n");
    exit(EXIT_FAILURE);
  }
  __DB_DATABASE = calloc(strlen(c->valuestring) +1, sizeof(char));
  strcpy(__DB_DATABASE, c->valuestring);

  c = vars_get_JSON_var(root, "Database Username");
  if (!cJSON_IsString(c))
  {
    fprintf(stderr, "Variable \"Database Username\" must be a string\n");
    exit(EXIT_FAILURE);
  }
  __DB_USERNAME = calloc(strlen(c->valuestring) + 1, sizeof(char));
  strcpy(__DB_USERNAME, c->valuestring);

  c = vars_get_JSON_var(root, "Database Password");
  if (!cJSON_IsString(c))
  {
    fprintf(stderr, "Variable \"Database Password\" must be a string\n");
    exit(EXIT_FAILURE);
  }
  __DB_PASSWORD = calloc(strlen(c->valuestring) + 1, sizeof(char));
  strcpy(__DB_PASSWORD, c->valuestring);
  c = vars_get_JSON_var(root, "PDF Title");
  if (!cJSON_IsString(c) || *( strchrnul(cJSON_GetStringValue(c), ' ') ) == ' '  )
  {
    fprintf(stderr, "Variable \"PDF Title\" must be a string and must'nt contain whitespaces\n");
    exit(EXIT_FAILURE);
  }
  __PDF_TITLE = calloc(strlen(c->valuestring) + 1, sizeof(char));
  strcpy(__PDF_TITLE, c->valuestring);
  if(strchr(__PDF_TITLE, '_') != NULL)
  {
    fprintf(stderr, "Variable \"PDF Title\" Contains an `_` character which is not allowed!\n");
    exit(EXIT_FAILURE);
  }

  cJSON_Delete(root);

  char * chr = calloc(strlen("if [ ! -d \"\" ]; then mkdir ; fi;") + strlen(TMP_PATH)*2 +1 , sizeof(char));
  sprintf(chr, "if [ ! -d \"%s\" ]; then mkdir %s; fi;", TMP_PATH, TMP_PATH);
  system(chr);
  free(chr);

  return;
}

// DD-MM-YYYY
int64_t parse_time(const char* Date)
{
  time_t re = 0;
  if(Date == NULL)
    goto skip;

  struct tm *T = calloc(1, sizeof(struct tm));
  char *ptra = (char *)Date;
  char *ptrb = strchrnul(ptra, '-');
  if(ptra == ptrb)
    goto skip;

  ptrb--;

  T->tm_mday += strtol(ptra, &ptrb, 10);

  if(*(ptrb + 1) == '\0')
    goto skip;

  ptra = ptrb +1;

  ptrb = strchrnul(ptra, '-');
  if(ptra == ptrb)
    goto skip;

  ptrb--;
  
  T->tm_mon = (int)strtol( ptra, &ptrb, 10) - 1;
  if(*(ptrb + 1) == '\0')
    goto skip;

  ptra = ptrb +1;

  ptrb = strchrnul(ptra, '-');
  if(ptra == ptrb)
    goto skip;

  ptrb--;
  int y = strtol(ptra, &ptrb, 10);
  T->tm_year += y - 1900 ; 
  re =  mktime(T);
  skip:;
  free(T);
  return re;
}
char *convert_time(time_t i) {
  char * re = calloc(sizeof(re), 26);
  struct tm *tm;
  tm = localtime(&i);

  strftime(re, 26, "%d-%m-%Y", tm);
  return re;
}
char *convert_time_extra(int64_t i) {
  char * re = calloc(sizeof(re), 26);
  struct tm *tm;
  tm = localtime(&i);

  tm->tm_mon++;
  tm->tm_mday++;
  strftime(re, 26, "%d-%m-%Y@%H:%M:%S", tm);
  return re;
}
char* ltoa(int64_t i)
{
  char * re = calloc(sizeof(char), 22);

  snprintf(re, 21, "%ld", i);
  return re;
}
