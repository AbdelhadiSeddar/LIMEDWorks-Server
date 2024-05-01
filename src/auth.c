#include "auth.h"
#include "vars.h"
#include <stdio.h>
#include <time.h>
#include <uuid/uuid.h>
#include <SNF/hashtable.h>

int __AUTH_INIT = 0;
typedef struct AUTH_CONTENT_t {
  int     id;
  char*   email;
  char*   pswd;
  int     admin;
  time_t  date;
} AUTH_CONTENT;

SNF_ht *auth_ht = NULL;

_Atomic int logins = 0;

void auth_initialize(void)
{
  auth_ht = snf_hashtable_inis(__MAX_LOGINS);
  logins = 0;
  __AUTH_INIT = 1;
}

int auth_login(char **TokenOut, int id, const char* Email, const char* Pass, int admin) {
  if(Email == NULL || Pass == NULL)
    return -1;

  AUTH_CONTENT * auth = calloc(1, sizeof(AUTH_CONTENT));
  
  auth->email = calloc(strlen(Email) +1 , sizeof(char));
  strncpy(auth->email, Email, strlen(Email) + 1);

  auth->pswd = calloc(strlen(Pass) +1, sizeof(char));
  strncpy(auth->pswd, Pass, strlen(Pass) + 1);

  auth->id = id;
  auth->date = time(NULL);

  auth->admin = admin;

  uuid_t token_uuid;
  *TokenOut = calloc(37, sizeof(char));
  uuid_generate_time_safe(token_uuid);
  uuid_unparse_lower(token_uuid, *TokenOut);

  int re = snf_hashtable_insert(auth_ht, *TokenOut, auth);
  if (re >= 0)
    logins++;
  return re;
}

int auth_logout(const char *Token)
{
  if(Token == NULL)
    return -1;
  
  SNF_ht_item* item = snf_hashtable_delete(auth_ht, Token);
  
  if(item == NULL) {
    return 0;
  }

  logins--;
  return 1;
}

int auth_check_token(const char *Token) 
{
  if(Token == NULL)
    return -1;

  SNF_ht_item*re = snf_hashtable_lookup(auth_ht, Token);
  return re != NULL;
}

int auth_check_passwd(const char *Token, const char*Pass)
{
  if(Token == NULL || Pass == NULL)
    return -1;

  SNF_ht_item *item = snf_hashtable_lookup(auth_ht, Token);

  if(item == NULL)
    return 0;

  return !strcmp(((AUTH_CONTENT *)item->Content)->pswd, Pass) ? 1 : 2;
}
int auth_check_id(const char*Token, int id)
{
  if(Token == NULL)
    return -1;

  SNF_ht_item *item = snf_hashtable_lookup(auth_ht, Token);

  if(item == NULL)
    return 0;

  return ((AUTH_CONTENT *)item->Content)->id == id ? 1 : 2;
}

int auth_check_admin(const char *Token)
{
  if(Token == NULL )
    return -1;

  SNF_ht_item *item = snf_hashtable_lookup(auth_ht, Token);

  if(item == NULL)
    return 0;

  return ((AUTH_CONTENT *)item->Content)->admin ? 1 : 2;
}
int auth_get_id(const char*Token) {
  if(Token == NULL)
    return -1;

  SNF_ht_item *item = snf_hashtable_lookup(auth_ht, Token);

  if(item == NULL)
    return 0;

  return ((AUTH_CONTENT *)item->Content)->id;
}
int auth_change_passwd(const char* Token, const char* NewPassword)
{
  if(Token == NULL)
    return -1;

  SNF_ht_item *item = snf_hashtable_lookup(auth_ht, Token);

  if(item == NULL)
    return 0;

  ((AUTH_CONTENT *)item->Content)->pswd = (char *)NewPassword;
  return 1;
}
